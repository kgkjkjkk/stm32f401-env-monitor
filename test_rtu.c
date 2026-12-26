#include "industrial.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    Ring q={0}; uint8_t b=0;
    for (int i=0;i<127;i++) assert(put_byte(&q,i));
    assert(!put_byte(&q,255) && q.lost==1);
    for (int i=0;i<127;i++) assert(get_byte(&q,&b) && b==i);
    assert(!get_byte(&q,&b));
    assert(crc16((const uint8_t*)"123456789",9)==0x4b37);
    uint8_t p[8]={1,4,0,0,0,5}, out[15];
    Reading r={0,OK,-125,5010};
    for(unsigned i=0;i<86400;i++) {
        r.sequence=i;
        r.status=i%17==0?IO_ERROR:OK;
        uint16_t crc=crc16(p,6); p[6]=crc; p[7]=crc>>8;
        for(unsigned j=0;j<8;j++) assert(put_byte(&q,p[j]));
        for(unsigned j=0;j<8;j++) assert(get_byte(&q,&p[j]));
        assert(respond(p,8,r,out)==15 && !crc16(out,15));
        assert(out[4]==r.status && out[5]==(r.status==OK?0xff:0x80));
        assert(out[12]==(i&255) && out[10]==(i>>16));
    }
    p[7]^=1;
    assert(!respond(p,8,r,out));
    assert(!respond(p,7,r,out));
    for(unsigned j=1;j<=3;j++){
        p[1]=j==1?3:4; p[3]=j==2?5:0; p[5]=j==3?0:1;
        uint16_t crc=crc16(p,6); p[6]=crc; p[7]=crc>>8;
        assert(respond(p,8,r,out)==5 && out[2]==j && !crc16(out,5));
    }
    puts("PASS: 86400 simulated polls, queue wrap, rejection and exception responses");
}
