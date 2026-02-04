#ifndef _AUDIO_TOMCAT_H_
#define _AUDIO_TOMCAT_H_


struct sys_tomcat_pram {
    u32 voice_energy;
    u8  workmode;
};

#define TOMCAT_LISTENING        0x00
#define TOMCAT_SPEAKING         0x01
#define TOMCAT_PLAYING          0x02


extern struct sys_tomcat_pram tomcat_pram;

#endif