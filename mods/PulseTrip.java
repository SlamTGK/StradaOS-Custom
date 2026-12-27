package com.stradaos.launcher;

/** Только измеренные интервалы. Время измерений монотонное, координаты не хранятся. */
final class PulseTrip {
    long first, last, moving, stopped;
    double km;
    private float previous;
    private boolean fromObd;
    void sample(long at,float speed,boolean obd){
        if(at<=last || !(speed>=0 && speed<300))return;
        if(first==0)first=at;
        long dt=at-last;
        if(last!=0 && dt<=2500 && obd==fromObd){
            if(previous>=2 || speed>=2){
                km+=(previous+speed)*dt/7200000d;
                moving+=dt;
            }else stopped+=dt;
        }
        last=at;previous=speed;fromObd=obd;
    }
    int missing(long now){
        long total=now-first;
        return first==0||total<=0?0:(int)Math.round(100d*(total-moving-stopped)/total);
    }
}
