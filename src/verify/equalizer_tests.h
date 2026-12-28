#pragma once
#include "../host/audio/equalizer.h"

static uint64_t test_curve(int index,int half_db) {
    uint64_t word=1;
    for (int i=9;i>=0;i--) word=word*64+24+(index<0 || index==i ? half_db : 0);
    return word;
}

static void equalizer_tests(void) {
    static float block[48000*2];
    for (int i=0;i<10;i++) {
        uint64_t word=test_curve(i,-12);
        for (int j=0;j<10;j++) assert(eq_half_db(word,j)==(i==j ? -12 : 0));
        eg_equalizer(word);
        double before=0,after=0;
        for (int n=0;n<48000;n++) {
            block[2*n]=.25*sin(6.283185307179586*31.25*(1<<i)*n/48000);
            block[2*n+1]=0;
            if (n>=24000) before+=block[2*n]*block[2*n];
        }
        equalize(block,48000,48000,1);
        for (int n=24000;n<48000;n++) {
            after+=block[2*n]*block[2*n];
            assert(block[2*n+1]==0);
        }
        assert(fabs(10*log10(after/before)+6)<.02);
    }
    // A +12 dB bell with 12 dB of trim preserves its center and cuts DC.
    eg_equalizer(test_curve(5,24));
    for (int n=0;n<48000;n++) {
        block[2*n]=.25*sin(6.283185307179586*1000*n/48000);
        block[2*n+1]=.25f;
    }
    equalize(block,48000,48000,1);
    assert(fabs(block[2*47964]-.25)<.0001);
    assert(fabs(block[95999]-.25*pow(10,-.6))<.0001);
    eg_equalizer(test_curve(-1,0));
    for (int n=0;n<96000;n++) block[n]=1.25f;
    equalize(block,48000,48000,1);
    for (int n=0;n<96000;n++) assert(block[n]==1.25f);
    const unsigned rates[]={8000,44100,48000,96000,384000};
    for (int r=0;r<5;r++) {
        for (int i=0;i<160;i++) {
            eg_equalizer(test_curve(-1,i<100 || i%2 ? 24 : -24));
            for (int n=0;n<257;n++) {
                block[2*n]=.99*sin((i*257+n)*.17);
                block[2*n+1]=-block[2*n];
            }
            equalize(block,257,rates[r],i==0);
            for (int n=0;n<257;n++) {
                assert(fabsf(block[2*n])<=1 && block[2*n+1]==-block[2*n]);
            }
        }
        eg_equalizer(0);
        for (int n=0;n<96000;n++) block[n]=.25f;
        equalize(block,48000,rates[r],0);
        for (int n=24000;n<96000;n++) assert(block[n]==.25f);
    }
}
