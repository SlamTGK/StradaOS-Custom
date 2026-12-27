package com.stradaos.launcher;
class PulseTripTest {
    public static void main(String[] args){
        PulseTrip t=new PulseTrip();
        for(int i=1;i<=61;i++){
            t.sample(i*1000,60,true);
            t.sample(i*1000,60,true);
        }
        if(Math.abs(t.km-1)>.00001||t.moving!=60000)throw new AssertionError();
        t.sample(121000,60,true);
        if(t.missing(121000)!=50)throw new AssertionError();
        t.sample(122000,0,false);
        t.sample(123000,0,false);
        if(t.stopped!=1000||t.moving!=60000)throw new AssertionError();
    }
}
