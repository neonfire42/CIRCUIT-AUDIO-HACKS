"""Offline timing model for A15 at 48 kHz. Does not generate firmware."""
from dataclasses import dataclass
from itertools import cycle

# One tick is 1/3 us. The DSP publishes 32 stereo frames at a time.
BLOCK = 2000
USB_FRAME = 3000


@dataclass(frozen=True)
class Buffers:
    dsp_slots: int
    arm_frames: int
    prime_frames: int
    low_watermark: int
    high_watermark: int


A15 = Buffers(4, 224, 128, 96, 176)
WIDER = Buffers(24, 768, 640, 608, 736)


@dataclass
class Result:
    dropped_blocks: int = 0
    inserted_frames: int = 0
    longest_silence_frames: int = 0
    maximum_slots: int = 0
    skipped_busy: int = 0


@dataclass(frozen=True)
class Turn:
    delay_us: int
    block_limit: int = 2
    lock_busy: bool = False


def simulate(turns, block_us, *, seconds=10, usb_phase=0, buffers=A15, second_below=None):
    """Run producer, serialized reader/ACK and USB consumption independently.

    A turn begins after its fixed stock work. A busy turn skips capture, so
    splitting a lock hold into short checks cannot create DSP access.
    `block_us` includes all costs for a read and ACK. A15's timestamps cannot
    measure a single read, so this remains a model input.
    """
    turns = cycle(turns)
    turn = next(turns)
    result = Result()
    armed = False
    slots = frames = streak = pass_blocks = 0
    next_block, next_usb = 0, usb_phase
    next_pass = 3 * turn.delay_us
    idle = 3_000_000 * seconds + 1
    complete = idle
    while (now := min(next_block, next_usb, next_pass, complete)) < idle - 1:
        if now == next_block:
            next_block += BLOCK
            if slots == buffers.dsp_slots:
                result.dropped_blocks += 1
            else:
                slots += 1
                result.maximum_slots = max(result.maximum_slots, slots)
        if now == complete:
            slots -= 1
            frames += 32
            pass_blocks += 1
            complete = idle
            next_pass = now
        if now == next_usb:
            next_usb += USB_FRAME
            armed |= frames >= buffers.prime_frames
            if armed:
                requested = 48 + (frames > buffers.high_watermark) - (frames < buffers.low_watermark)
                available = min(frames, requested)
                frames -= available
                padded = 48 - available if available < requested else 0
                if available:
                    streak = 0
                streak += padded
                result.inserted_frames += padded
                result.longest_silence_frames = max(result.longest_silence_frames, streak)
        if now == next_pass:
            if (not turn.lock_busy and slots and pass_blocks < turn.block_limit and
                    (not pass_blocks or second_below is None or frames < second_below) and
                    frames <= buffers.arm_frames - 32):
                complete = now + 3 * block_us
                next_pass = idle
            else:
                result.skipped_busy += turn.lock_busy
                pass_blocks = 0
                turn = next(turns)
                next_pass = now + 3 * turn.delay_us
    return result


def scenarios():
    regular = [Turn(delay) for delay in (250, 500, 250, 400)] * 200
    short_callbacks = [Turn(250, 1)] * 35 + [Turn(250)]
    lock_held = [Turn(250, 1, lock_busy=True)] * 35 + [Turn(250)]
    scenarios = [
        ('baseline short gaps', regular, 400, True),
        ('short gaps but slower reads', regular, 550, False),
        ('9 ms of callbacks without checkpoints', regular + [Turn(9000)], 400, False),
        ('9 ms of short callbacks with checkpoints', regular + short_callbacks, 400, True),
        ('9 ms in a single callback', regular + [Turn(9000, 1)], 400, False),
        ('9 ms with the DSP lock occupied', regular + lock_held, 400, False),
    ]
    scenarios = [(name, turns, read, A15, expected) for name, turns, read, expected in scenarios]
    scenarios.extend([
        ('wider buffers and short callback checkpoints', regular + short_callbacks, 400, WIDER, True),
        ('wider buffers and 9 ms busy lock', regular + lock_held, 400, WIDER, True),
        ('wider buffers and one 11 ms stall', regular + [Turn(11000)], 400, WIDER, True),
        ('one 11 ms stall and 475 us block reads', regular + [Turn(11000)], 475, WIDER, True),
        ('one 11 ms stall and 500 us block reads', regular + [Turn(11000)], 500, WIDER, False),
        ('wider buffers and consecutive 11 ms stalls', regular + [Turn(11000)] * 2, 400, WIDER, False),
        ('wider buffers with sustained slow reads', regular, 550, WIDER, False),
        ('wider buffers with A15 watermarks', regular + [Turn(11000)], 400,
         Buffers(24, 768, 640, A15.low_watermark, A15.high_watermark), False),
    ])
    return scenarios


def main():
    # Evaluate over a range of packet phases so the earliest 1 ms packet
    # boundary cannot hide an underrun. No distribution is inferred from the
    # single recorded 9 ms maximum outside the two DSP workers.
    for name, turns, read, buffers, expect_continuous in scenarios():
        runs = [simulate(turns, read, seconds=60, usb_phase=phase, buffers=buffers)
                for phase in range(0, USB_FRAME, 375)]
        drops = max(r.dropped_blocks for r in runs)
        pads = max(r.inserted_frames for r in runs)
        longest = max(r.longest_silence_frames for r in runs)
        assert (drops == 0 and pads == 0) == expect_continuous
        busy = max(r.skipped_busy for r in runs)
        print(f'{name}: {drops} drops, {pads} padded frames, longest silence {longest} frames, {busy} busy checks')


if __name__ == '__main__':
    main()
