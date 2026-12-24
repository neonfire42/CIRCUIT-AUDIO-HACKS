"""Two slots, 32 frames at 48 kHz. Synthetic elapsed times in 1/3 ns."""
def simulate(hz,cost):
    slot=[0,0];free=0;drops=0;nextslot=0
    for k in range(90000):
        t=k*2000000
        if slot[nextslot]>t:
            drops+=1
            continue
        # 45 reads and one ACK, modeled at six bytes each. Add 30 us
        # scheduler delay every 17 blocks. No other DSP traffic modeled.
        start=max(t,free)
        free=start+46*(48*3000000000//hz+cost*3)+(90000 if k%17==0 else 0)
        slot[nextslot]=free
        nextslot^=1
    return drops
for hz in (3750000,15000000):
    print(hz,'Hz; wire us',46*48e6/hz,'overhead budget per op us',(1e6/1500-46*48e6/hz)/46)
    for cost in (1000,2000,5000,10000,12000):
        print(cost/1000,'us extra per operation:',simulate(hz,cost),'missed blocks of 90000')
