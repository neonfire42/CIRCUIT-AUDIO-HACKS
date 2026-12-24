; Candidate vector target P:34d7. Original vector JSR remains a JSR.
; Initialize gate to zero before installing vector. Fault requires reset.
; ARM writes slot base then ARM token using stock commands; sends one dummy word.
; Finish stages ACK while gate remains custom; zero ACK clock clears gate.
gate:
move x0,y:$2000
move x:$3e4a,x0
nop
jclr #0,x0,>gate_next0
jset #1,x0,>gate_next0
jset #2,x0,>gate_next0
jset #3,x0,>gate_next0
jset #4,x0,>gate_next0
jset #5,x0,>gate_next0
jset #6,x0,>gate_next0
jset #7,x0,>gate_next0
jclr #8,x0,>gate_next0
jset #9,x0,>gate_next0
jclr #10,x0,>gate_next0
jset #11,x0,>gate_next0
jclr #12,x0,>gate_next0
jset #13,x0,>gate_next0
jclr #14,x0,>gate_next0
jset #15,x0,>gate_next0
jset #16,x0,>gate_next0
jset #17,x0,>gate_next0
jclr #18,x0,>gate_next0
jset #19,x0,>gate_next0
jset #20,x0,>gate_next0
jset #21,x0,>gate_next0
jclr #22,x0,>gate_next0
jset #23,x0,>gate_next0
jmp >arm
gate_next0:
jset #0,x0,>gate_next1
jclr #1,x0,>gate_next1
jset #2,x0,>gate_next1
jset #3,x0,>gate_next1
jset #4,x0,>gate_next1
jset #5,x0,>gate_next1
jset #6,x0,>gate_next1
jset #7,x0,>gate_next1
jclr #8,x0,>gate_next1
jset #9,x0,>gate_next1
jclr #10,x0,>gate_next1
jset #11,x0,>gate_next1
jclr #12,x0,>gate_next1
jset #13,x0,>gate_next1
jclr #14,x0,>gate_next1
jset #15,x0,>gate_next1
jset #16,x0,>gate_next1
jset #17,x0,>gate_next1
jclr #18,x0,>gate_next1
jset #19,x0,>gate_next1
jset #20,x0,>gate_next1
jset #21,x0,>gate_next1
jclr #22,x0,>gate_next1
jset #23,x0,>gate_next1
jmp >payload
gate_next1:
jclr #0,x0,>gate_next2
jclr #1,x0,>gate_next2
jset #2,x0,>gate_next2
jset #3,x0,>gate_next2
jset #4,x0,>gate_next2
jset #5,x0,>gate_next2
jset #6,x0,>gate_next2
jset #7,x0,>gate_next2
jclr #8,x0,>gate_next2
jset #9,x0,>gate_next2
jclr #10,x0,>gate_next2
jset #11,x0,>gate_next2
jclr #12,x0,>gate_next2
jset #13,x0,>gate_next2
jclr #14,x0,>gate_next2
jset #15,x0,>gate_next2
jset #16,x0,>gate_next2
jset #17,x0,>gate_next2
jclr #18,x0,>gate_next2
jset #19,x0,>gate_next2
jset #20,x0,>gate_next2
jset #21,x0,>gate_next2
jclr #22,x0,>gate_next2
jset #23,x0,>gate_next2
jmp >finish
gate_next2:
jset #0,x0,>gate_next3
jset #1,x0,>gate_next3
jclr #2,x0,>gate_next3
jset #3,x0,>gate_next3
jset #4,x0,>gate_next3
jset #5,x0,>gate_next3
jset #6,x0,>gate_next3
jset #7,x0,>gate_next3
jclr #8,x0,>gate_next3
jset #9,x0,>gate_next3
jclr #10,x0,>gate_next3
jset #11,x0,>gate_next3
jclr #12,x0,>gate_next3
jset #13,x0,>gate_next3
jclr #14,x0,>gate_next3
jset #15,x0,>gate_next3
jset #16,x0,>gate_next3
jset #17,x0,>gate_next3
jclr #18,x0,>gate_next3
jset #19,x0,>gate_next3
jset #20,x0,>gate_next3
jset #21,x0,>gate_next3
jclr #22,x0,>gate_next3
jset #23,x0,>gate_next3
jmp >drain
gate_next3:
jset #0,x0,>stock_gate
jclr #1,x0,>stock_gate
jclr #2,x0,>stock_gate
jset #3,x0,>stock_gate
jset #4,x0,>stock_gate
jset #5,x0,>stock_gate
jset #6,x0,>stock_gate
jset #7,x0,>stock_gate
jclr #8,x0,>stock_gate
jset #9,x0,>stock_gate
jclr #10,x0,>stock_gate
jset #11,x0,>stock_gate
jclr #12,x0,>stock_gate
jset #13,x0,>stock_gate
jclr #14,x0,>stock_gate
jset #15,x0,>stock_gate
jset #16,x0,>stock_gate
jset #17,x0,>stock_gate
jclr #18,x0,>stock_gate
jset #19,x0,>stock_gate
jset #20,x0,>stock_gate
jset #21,x0,>stock_gate
jclr #22,x0,>stock_gate
jset #23,x0,>stock_gate
jmp >ack_pending
stock_gate:
move y:$2000,x0
jmp >$0156
arm:
movep x:$ffff94,x0
nop
jset #0,x0,>fault_gate
jset #1,x0,>fault_gate
jset #2,x0,>fault_gate
jset #3,x0,>fault_gate
jset #4,x0,>fault_gate
jset #5,x0,>fault_gate
jset #6,x0,>fault_gate
jset #7,x0,>fault_gate
jset #8,x0,>fault_gate
jset #9,x0,>fault_gate
jset #10,x0,>fault_gate
jset #11,x0,>fault_gate
jset #12,x0,>fault_gate
jset #13,x0,>fault_gate
jset #14,x0,>fault_gate
jset #15,x0,>fault_gate
jset #16,x0,>fault_gate
jset #17,x0,>fault_gate
jset #18,x0,>fault_gate
jset #19,x0,>fault_gate
jset #20,x0,>fault_gate
jset #21,x0,>fault_gate
jset #22,x0,>fault_gate
jset #23,x0,>fault_gate
move x:$3e40,x0
nop
jset #0,x0,>fault_gate
jset #1,x0,>fault_gate
jset #2,x0,>fault_gate
jset #3,x0,>fault_gate
jset #4,x0,>fault_gate
jset #5,x0,>fault_gate
jset #6,x0,>fault_gate
jset #7,x0,>fault_gate
jset #8,x0,>fault_gate
jset #9,x0,>fault_gate
jset #10,x0,>fault_gate
jset #11,x0,>fault_gate
jset #12,x0,>fault_gate
jset #13,x0,>fault_gate
jset #14,x0,>fault_gate
jset #15,x0,>fault_gate
jset #16,x0,>fault_gate
jset #17,x0,>fault_gate
jset #18,x0,>fault_gate
jset #19,x0,>fault_gate
jset #20,x0,>fault_gate
jset #21,x0,>fault_gate
jset #22,x0,>fault_gate
jset #23,x0,>fault_gate
move x:$3e4b,x0
nop
slot_check:
jset #23,x0,>fault_gate
slot_checkl:
jset #22,x0,>fault_gate
slot_checkll:
jset #21,x0,>fault_gate
slot_checklll:
jset #20,x0,>fault_gate
slot_checkllll:
jset #19,x0,>fault_gate
slot_checklllll:
jset #18,x0,>fault_gate
slot_checkllllll:
jset #17,x0,>fault_gate
slot_checklllllll:
jset #16,x0,>fault_gate
slot_checkllllllll:
jset #15,x0,>fault_gate
slot_checklllllllll:
jset #14,x0,>fault_gate
slot_checkllllllllll:
jclr #13,x0,>fault_gate
slot_checkllllllllllh:
jclr #12,x0,>fault_gate
slot_checkllllllllllhh:
jset #11,x0,>slot_checkllllllllllhhh
slot_checkllllllllllhhl:
jclr #10,x0,>fault_gate
slot_checkllllllllllhhlh:
jset #9,x0,>slot_checkllllllllllhhlhh
slot_checkllllllllllhhlhl:
jset #8,x0,>slot_checkllllllllllhhlhlh
slot_checkllllllllllhhlhll:
jset #7,x0,>slot_checkllllllllllhhlhllh
slot_checkllllllllllhhlhlll:
jset #6,x0,>slot_checkllllllllllhhlhlllh
slot_checkllllllllllhhlhllll:
jset #5,x0,>slot_checkllllllllllhhlhllllh
slot_checkllllllllllhhlhlllll:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhllllll:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhlllllll:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhllllllll:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlllllllll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhllllllllll:
jmp >slot_ok
slot_checkllllllllllhhlhllllh:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhllllhl:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhllllhlh:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhllllhlhh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhllllhlhhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhllllhlhhll:
jmp >slot_ok
slot_checkllllllllllhhlhlllh:
jset #5,x0,>fault_gate
slot_checkllllllllllhhlhlllhl:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhlllhlh:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhlllhlhh:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhlllhlhhl:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlllhlhhll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhlllhlhhlll:
jmp >slot_ok
slot_checkllllllllllhhlhllh:
jset #6,x0,>slot_checkllllllllllhhlhllhh
slot_checkllllllllllhhlhllhl:
jset #5,x0,>slot_checkllllllllllhhlhllhlh
slot_checkllllllllllhhlhllhll:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhllhlll:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhllhllll:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhllhllllh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhllhllllhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhllhllllhll:
jmp >slot_ok
slot_checkllllllllllhhlhllhlh:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhllhlhh:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhllhlhhl:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhllhlhhll:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhllhlhhlll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhllhlhhllll:
jmp >slot_ok
slot_checkllllllllllhhlhllhh:
jset #5,x0,>fault_gate
slot_checkllllllllllhhlhllhhl:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhllhhlh:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhllhhlhh:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhllhhlhhh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhllhhlhhhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhllhhlhhhll:
jmp >slot_ok
slot_checkllllllllllhhlhlh:
jset #7,x0,>slot_checkllllllllllhhlhlhh
slot_checkllllllllllhhlhlhl:
jset #6,x0,>slot_checkllllllllllhhlhlhlh
slot_checkllllllllllhhlhlhll:
jset #5,x0,>slot_checkllllllllllhhlhlhllh
slot_checkllllllllllhhlhlhlll:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhlhllll:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhlhllllh:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhlhllllhl:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlhllllhll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhlhllllhlll:
jmp >slot_ok
slot_checkllllllllllhhlhlhllh:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhlhllhh:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhlhllhhl:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhlhllhhlh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlhllhhlhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhlhllhhlhll:
jmp >slot_ok
slot_checkllllllllllhhlhlhlh:
jclr #5,x0,>fault_gate
slot_checkllllllllllhhlhlhlhh:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhlhlhhl:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhlhlhhll:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhlhlhhlll:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlhlhhllll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhlhlhhlllll:
jmp >slot_ok
slot_checkllllllllllhhlhlhh:
jset #6,x0,>slot_checkllllllllllhhlhlhhh
slot_checkllllllllllhhlhlhhl:
jset #5,x0,>slot_checkllllllllllhhlhlhhlh
slot_checkllllllllllhhlhlhhll:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhlhhlll:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhlhhlllh:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhlhhlllhh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlhhlllhhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhlhhlllhhll:
jmp >slot_ok
slot_checkllllllllllhhlhlhhlh:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhlhhlhh:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhlhhlhhh:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhlhhlhhhl:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlhhlhhhll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhlhhlhhhlll:
jmp >slot_ok
slot_checkllllllllllhhlhlhhh:
jclr #5,x0,>fault_gate
slot_checkllllllllllhhlhlhhhh:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhlhhhhl:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhlhhhhll:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhlhhhhllh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhlhhhhllhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhlhhhhllhll:
jmp >slot_ok
slot_checkllllllllllhhlhh:
jset #8,x0,>slot_checkllllllllllhhlhhh
slot_checkllllllllllhhlhhl:
jset #7,x0,>slot_checkllllllllllhhlhhlh
slot_checkllllllllllhhlhhll:
jset #6,x0,>slot_checkllllllllllhhlhhllh
slot_checkllllllllllhhlhhlll:
jset #5,x0,>slot_checkllllllllllhhlhhlllh
slot_checkllllllllllhhlhhllll:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhhllllh:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhhllllhl:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhhllllhll:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhllllhlll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhllllhllll:
jmp >slot_ok
slot_checkllllllllllhhlhhlllh:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhhlllhh:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhhlllhhh:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhhlllhhhh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhlllhhhhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhlllhhhhll:
jmp >slot_ok
slot_checkllllllllllhhlhhllh:
jclr #5,x0,>fault_gate
slot_checkllllllllllhhlhhllhh:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhhllhhl:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhhllhhlh:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhhllhhlhl:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhllhhlhll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhllhhlhlll:
jmp >slot_ok
slot_checkllllllllllhhlhhlh:
jset #6,x0,>slot_checkllllllllllhhlhhlhh
slot_checkllllllllllhhlhhlhl:
jset #5,x0,>fault_gate
slot_checkllllllllllhhlhhlhll:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhhlhllh:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhhlhllhl:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhhlhllhlh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhlhllhlhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhlhllhlhll:
jmp >slot_ok
slot_checkllllllllllhhlhhlhh:
jset #5,x0,>slot_checkllllllllllhhlhhlhhh
slot_checkllllllllllhhlhhlhhl:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhhlhhll:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhhlhhlll:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhhlhhllll:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhlhhlllll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhlhhllllll:
jmp >slot_ok
slot_checkllllllllllhhlhhlhhh:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhhlhhhl:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhhlhhhlh:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhhlhhhlhh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhlhhhlhhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhlhhhlhhll:
jmp >slot_ok
slot_checkllllllllllhhlhhh:
jset #7,x0,>slot_checkllllllllllhhlhhhh
slot_checkllllllllllhhlhhhl:
jset #6,x0,>slot_checkllllllllllhhlhhhlh
slot_checkllllllllllhhlhhhll:
jset #5,x0,>fault_gate
slot_checkllllllllllhhlhhhlll:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhhhlllh:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhhhlllhh:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhhhlllhhl:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhhlllhhll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhhlllhhlll:
jmp >slot_ok
slot_checkllllllllllhhlhhhlh:
jset #5,x0,>slot_checkllllllllllhhlhhhlhh
slot_checkllllllllllhhlhhhlhl:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhhhlhll:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhhhlhlll:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhhhlhlllh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhhlhlllhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhhlhlllhll:
jmp >slot_ok
slot_checkllllllllllhhlhhhlhh:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhhhlhhh:
jset #3,x0,>fault_gate
slot_checkllllllllllhhlhhhlhhhl:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhhhlhhhll:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhhlhhhlll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhhlhhhllll:
jmp >slot_ok
slot_checkllllllllllhhlhhhh:
jset #6,x0,>slot_checkllllllllllhhlhhhhh
slot_checkllllllllllhhlhhhhl:
jset #5,x0,>fault_gate
slot_checkllllllllllhhlhhhhll:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhlhhhhllh:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhhhhllhh:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhlhhhhllhhh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhhhllhhhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhhhllhhhll:
jmp >slot_ok
slot_checkllllllllllhhlhhhhh:
jset #5,x0,>fault_gate
slot_checkllllllllllhhlhhhhhl:
jset #4,x0,>fault_gate
slot_checkllllllllllhhlhhhhhll:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhlhhhhhllh:
jset #2,x0,>fault_gate
slot_checkllllllllllhhlhhhhhllhl:
jset #1,x0,>fault_gate
slot_checkllllllllllhhlhhhhhllhll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhlhhhhhllhlll:
jmp >slot_ok
slot_checkllllllllllhhh:
jclr #10,x0,>fault_gate
slot_checkllllllllllhhhh:
jset #9,x0,>fault_gate
slot_checkllllllllllhhhhl:
jclr #8,x0,>fault_gate
slot_checkllllllllllhhhhlh:
jclr #7,x0,>fault_gate
slot_checkllllllllllhhhhlhh:
jset #6,x0,>slot_checkllllllllllhhhhlhhh
slot_checkllllllllllhhhhlhhl:
jset #5,x0,>slot_checkllllllllllhhhhlhhlh
slot_checkllllllllllhhhhlhhll:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhhhlhhllh:
jset #3,x0,>fault_gate
slot_checkllllllllllhhhhlhhllhl:
jset #2,x0,>fault_gate
slot_checkllllllllllhhhhlhhllhll:
jset #1,x0,>fault_gate
slot_checkllllllllllhhhhlhhllhlll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhhhlhhllhllll:
jmp >slot_ok
slot_checkllllllllllhhhhlhhlh:
jclr #4,x0,>fault_gate
slot_checkllllllllllhhhhlhhlhh:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhhhlhhlhhh:
jclr #2,x0,>fault_gate
slot_checkllllllllllhhhhlhhlhhhh:
jset #1,x0,>fault_gate
slot_checkllllllllllhhhhlhhlhhhhl:
jset #0,x0,>fault_gate
slot_checkllllllllllhhhhlhhlhhhhll:
jmp >slot_ok
slot_checkllllllllllhhhhlhhh:
jclr #5,x0,>fault_gate
slot_checkllllllllllhhhhlhhhh:
jset #4,x0,>fault_gate
slot_checkllllllllllhhhhlhhhhl:
jclr #3,x0,>fault_gate
slot_checkllllllllllhhhhlhhhhlh:
jset #2,x0,>fault_gate
slot_checkllllllllllhhhhlhhhhlhl:
jset #1,x0,>fault_gate
slot_checkllllllllllhhhhlhhhhlhll:
jset #0,x0,>fault_gate
slot_checkllllllllllhhhhlhhhhlhlll:
jmp >slot_ok
slot_ok:
move r0,y:$2001
movec m0,y:$2002
movec #$00ffff,m0
move x:$3e4b,r0
nop
; READY checked by ARM under ownership; producer cannot overwrite a ready slot.
movep x:(r0)+,x:$ffff93
move r0,x:$3e48
move y:$2001,r0
movec y:$2002,m0
move #>$003e14,x0
nop
move x0,x:$3e47
move #>$00002b,x0
nop
move x0,x:$3e46
move #>$000000,x0
nop
move x0,x:$3e49
move #>$445502,x0
nop
move x0,x:$3e4a
jmp >gate_return
payload:
move y:$2000,x0
jmp >word_entry
finish:
movep x:$ffff94,x0
nop
jclr #0,x0,>fault_gate
jset #1,x0,>fault_gate
jclr #2,x0,>fault_gate
jset #3,x0,>fault_gate
jset #4,x0,>fault_gate
jset #5,x0,>fault_gate
jset #6,x0,>fault_gate
jset #7,x0,>fault_gate
jclr #8,x0,>fault_gate
jset #9,x0,>fault_gate
jclr #10,x0,>fault_gate
jset #11,x0,>fault_gate
jclr #12,x0,>fault_gate
jset #13,x0,>fault_gate
jclr #14,x0,>fault_gate
jset #15,x0,>fault_gate
jset #16,x0,>fault_gate
jset #17,x0,>fault_gate
jclr #18,x0,>fault_gate
jset #19,x0,>fault_gate
jset #20,x0,>fault_gate
jset #21,x0,>fault_gate
jclr #22,x0,>fault_gate
jset #23,x0,>fault_gate
move #>$445506,x0
nop
move x0,x:$3e4a
move #>$445506,x0
nop
move x0,x:$ffff93
jmp >gate_return
ack_pending:
movep x:$ffff94,x0
nop
jset #0,x0,>fault_gate
jset #1,x0,>fault_gate
jset #2,x0,>fault_gate
jset #3,x0,>fault_gate
jset #4,x0,>fault_gate
jset #5,x0,>fault_gate
jset #6,x0,>fault_gate
jset #7,x0,>fault_gate
jset #8,x0,>fault_gate
jset #9,x0,>fault_gate
jset #10,x0,>fault_gate
jset #11,x0,>fault_gate
jset #12,x0,>fault_gate
jset #13,x0,>fault_gate
jset #14,x0,>fault_gate
jset #15,x0,>fault_gate
jset #16,x0,>fault_gate
jset #17,x0,>fault_gate
jset #18,x0,>fault_gate
jset #19,x0,>fault_gate
jset #20,x0,>fault_gate
jset #21,x0,>fault_gate
jset #22,x0,>fault_gate
jset #23,x0,>fault_gate
move #>$000000,x0
nop
move x0,x:$3e4a
jmp >gate_return
drain:
movep x:$ffff94,x0
jmp >gate_return
fault_gate:
move #>$000002,x0
nop
move x0,x:$3e49
move #>$445504,x0
nop
move x0,x:$3e4a
gate_return:
move y:$2000,x0
rti
word_entry:
move x0,y:$2000
move r0,y:$2001
movec m0,y:$2002
movec #$00ffff,m0
 ; Drain the incoming word even on an invalid count.
movep x:$ffff94,x0
move a0,y:$2003
move a1,y:$2004
move a2,y:$2005
move x:$3e46,a
cmp #$000001,a
jlt >fault
cmp #$00002b,a
jgt >fault
move x:$3e47,r0
nop
move x0,x:(r0)+
move r0,x:$3e47
move x:$3e46,a
sub #$000001,a
nop
move a1,x:$3e46
jeq >complete
move x:$3e48,r0
nop
movep x:(r0)+,x:$ffff93
move r0,x:$3e48
jmp >restore_a
complete:
move #$01,x0
move x0,x:$3e49
move #>$445503,x0
nop
move x0,x:$3e4a
jmp >restore_a
fault:
move #$02,x0
move x0,x:$3e49
move #$00,x0
move x0,x:$3e46
move #>$445504,x0
nop
move x0,x:$3e4a
restore_a:
move y:$2003,a0
move y:$2004,a1
move y:$2005,a2
restore:
move y:$2000,x0
move y:$2001,r0
movec y:$2002,m0
rti

