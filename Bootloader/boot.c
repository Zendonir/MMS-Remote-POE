/* ATmega328P, 16 MHz, boot reset at byte 0x7000. Experimental; loads disconnected.
 * UART at 115200 with custom protocol (not STK500), I2C slave 0x29.
 * No application execution after interrupted update until full readback CRC succeeds. */
#include <avr/io.h>
#include <avr/boot.h>
#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <avr/wdt.h>
#include <util/twi.h>
#include <string.h>
#include "BootProtocol.h"
void reset_watchdog(void) __attribute__((naked,used,section(".init3")));
void reset_watchdog(void){MCUSR=0;wdt_disable();}
static uint8_t valid(void){return eeprom_read_byte((uint8_t*)BOOT_EE)==BOOT_VALID && eeprom_read_byte((uint8_t*)(BOOT_EE+1))==BOOT_VALID_INV;}
static void invalidate(void){eeprom_update_byte((uint8_t*)BOOT_EE,0);eeprom_busy_wait();}
static void markvalid(void){eeprom_update_byte((uint8_t*)(BOOT_EE+1),BOOT_VALID_INV);eeprom_update_byte((uint8_t*)BOOT_EE,BOOT_VALID);eeprom_busy_wait();}
static uint8_t page[SPM_PAGESIZE],resp[BOOT_RESP],tbuf[BOOT_FRAME],ubuf[BOOT_FRAME];
static uint16_t next;static uint32_t expected;static uint8_t started, owner, done;
static void reply(uint8_t cmd,uint8_t result){resp[0]=0xb7;resp[1]=cmd;resp[2]=result;resp[3]=valid();bw16(resp+4,next);bw16(resp+6,bcrc16(resp,6));}
static uint8_t writepage(uint16_t base){if(base>=APP_LIMIT||base%SPM_PAGESIZE)return 0;boot_page_erase(base);boot_spm_busy_wait();for(uint16_t i=0;i<SPM_PAGESIZE;i+=2)boot_page_fill(base+i,br16(page+i));boot_page_write(base);boot_spm_busy_wait();boot_rww_enable();for(uint16_t i=0;i<SPM_PAGESIZE;i++)if(pgm_read_byte_near(base+i)!=page[i])return 0;return 1;}
static void process(const uint8_t*b,uint8_t bus){uint8_t cmd=b[1];uint16_t addr=br16(b+2);if(b[0]!=0xb7||b[20]||b[21]||br16(b+22)!=bcrc16(b,22)){reply(cmd,BC_BAD);return;}if(cmd==BC_PING){reply(cmd,BC_OK);return;}
 if(done){reply(cmd,BC_ORDER);return;}
 if(cmd==BC_BEGIN){if(addr!=APP_LIMIT||(owner&&owner!=bus)){reply(cmd,BC_BAD);return;}invalidate();owner=bus;expected=br32(b+4);started=1;next=0;reply(cmd,BC_OK);return;}
 if(!started||owner!=bus){reply(cmd,BC_ORDER);return;}
 if(cmd==BC_DATA){if(addr!=next||next>=APP_LIMIT){reply(cmd,BC_ORDER);return;}memcpy(page+(next%SPM_PAGESIZE),b+4,16);next+=16;if(!(next%SPM_PAGESIZE)&&!writepage(next-SPM_PAGESIZE)){started=0;reply(cmd,BC_VERIFY);return;}reply(cmd,BC_OK);return;}
 if(cmd==BC_COMMIT){if(next!=APP_LIMIT||addr!=APP_LIMIT){reply(cmd,BC_ORDER);return;}uint32_t c=0xffffffffUL;for(uint16_t i=0;i<APP_LIMIT;i++)c=bcrc32byte(c,pgm_read_byte_near(i));if((c^0xffffffffUL)!=expected||pgm_read_word_near(0)==0xffff){started=0;reply(cmd,BC_VERIFY);return;}markvalid();done=1;TCNT1=0;reply(cmd,BC_OK);return;}reply(cmd,BC_BAD);
}
static void twack(void){TWCR=_BV(TWINT)|_BV(TWEN)|_BV(TWEA);}
static void jumpapp(void){TWCR=0;UCSR0B=0;TCCR1B=0;TIFR1=0xff;asm volatile("jmp 0");__builtin_unreachable();}
int main(void){cli();/* Step low, EN high, relays low before setting outputs. */
 PORTD=(PORTD&~(_BV(PD2)|_BV(PD3)))|_BV(PD4);DDRD|=_BV(PD2)|_BV(PD3)|_BV(PD4);PORTB&=~(_BV(PB0)|_BV(PB1)|_BV(PB4));DDRB|=_BV(PB0)|_BV(PB1)|_BV(PB4);
 UCSR0A=_BV(U2X0);UBRR0H=0;UBRR0L=16;UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);UCSR0B=_BV(RXEN0)|_BV(TXEN0);TWAR=BOOT_ADDR<<1;twack();TCCR1A=0;TCCR1B=_BV(CS12)|_BV(CS10);TCNT1=0;reply(BC_PING,BC_OK);
 uint8_t tn=0,ti=0,un=0,tx=0,transmit=0;uint16_t lastRx=0;
 for(;;){if((done||(!started&&valid()))&&TCNT1>=15625&&!transmit)jumpapp();
  if(TWCR&_BV(TWINT)){switch(TW_STATUS){case TW_SR_SLA_ACK:tn=0;break;case TW_SR_DATA_ACK:if(tn<BOOT_FRAME)tbuf[tn++]=TWDR;else tn=255;break;case TW_SR_STOP:if(tn==BOOT_FRAME)process(tbuf,1);else if(tn)reply(0,BC_BAD);tn=0;break;case TW_ST_SLA_ACK:ti=0;TWDR=resp[ti++];break;case TW_ST_DATA_ACK:TWDR=ti<BOOT_RESP?resp[ti++]:0xff;break;default:break;}twack();}
  if(UCSR0A&_BV(RXC0)){uint8_t v=UDR0;uint16_t now=TCNT1;if((uint16_t)(now-lastRx)>1562)un=0;lastRx=now;if(!un&&v!=0xb7)continue;ubuf[un++]=v;if(un==BOOT_FRAME){process(ubuf,2);un=0;tx=0;transmit=1;}}
  if(transmit&&(UCSR0A&_BV(UDRE0))){UDR0=resp[tx++];if(tx==BOOT_RESP)transmit=0;}
 }
}
