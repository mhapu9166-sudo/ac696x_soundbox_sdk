#ifndef __FB1527_H__
#define __FB1527_H__

typedef struct _FB1527_RFCODE_{
    u32 vol;
    bool cn;
    /* data */
}RF_CODE;


void u_ev1527_fun(void);
#endif