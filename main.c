
//#include <stdio.h>
#include <string.h>
#include "hardware/gpio.h"
#include "bsp/board_api.h"
#include "tusb.h"

#include "usb_descriptors.h"

// Pins definition
#define PIN_LATCH 2     // GP2
#define PIN_CLOCK 3     // GP3
#define PIN_C1_DATA1 4  // GP4
#define PIN_C2_DATA1 5  // GP5
#define PIN_C2_DATA2 6  // GP6
#define PIN_C2_SELECT 7 // GP7

// 2 bytes report, 1 byte for D-pad (hat) and 1 byte for Buttons.
typedef struct {
    uint8_t hat;
    uint8_t buttons; 
} __attribute__((packed)) GamepadReport;

typedef union {
    struct {
        uint32_t B : 1;         // Bit 1
        uint32_t Y : 1;         // Bit 2
        uint32_t Select : 1;    // Bit 3
        uint32_t Start : 1;     // Bit 4
        uint32_t UP : 1;        // Bit 5
        uint32_t DOWN : 1;      // Bit 6
        uint32_t LEFT : 1;      // Bit 7
        uint32_t RIGHT : 1;     // Bit 8
        uint32_t A : 1;         // Bit 9
        uint32_t X : 1;         // Bit 10
        uint32_t L : 1;         // Bit 11
        uint32_t R : 1;         // Bit 12
        uint32_t signature : 4; // Bits 13-16
        uint32_t connected : 1; // Bit 17
    } buttons;
    uint32_t raw;
} Inputs;



/*------------- MAIN -------------*/

void gong() {
  sleep_us(6); // To avoid garbage reads.
  gpio_put(PIN_CLOCK, 1); // Clock
  sleep_us(6);
  gpio_put(PIN_CLOCK, 0);
  sleep_us(6);
}

void read_c123(Inputs *C1, Inputs *C2,Inputs *C3) {
  gpio_put(PIN_LATCH, 1);
  sleep_us(12);
  gpio_put(PIN_LATCH, 0);
  sleep_us(1);

  for (int i = 0 ; i<17; i++ ) {
  
    uint32_t this = ~gpio_get_all();
    uint32_t p1 = this & (1 << PIN_C1_DATA1);
    if (p1 > 0) {
      C1->raw |= 1 << i;
    }
    uint32_t p2 = this & (1 << PIN_C2_DATA1);
    if (p2 > 0) {
      C2->raw |= 1 << i;
    }
    uint32_t p3 = this & (1 << PIN_C2_DATA2);
    if (p3 > 0) {
      C3->raw |= 1 << i;
    }

    gong();

  }
}

void read_c45(Inputs *C4, Inputs *C5) {
  for (int i = 0 ; i<17; i++ ) {
  
    uint32_t this = ~gpio_get_all();
    uint32_t p4 = this & (1 << PIN_C2_DATA1);
    if (p4 > 0) {
      C4->raw |= 1 << i;
    }
    uint32_t p5 = this & (1 << PIN_C2_DATA2);
    if (p5 > 0) {
      C5->raw |= 1 << i;
    }

    gong();

  }
}



void send_gamepad_report() {
  if (!tud_hid_ready()) 
    return;

  Inputs in_c1, in_c2, in_c3, in_c4, in_c5;
  in_c1.raw=0;
  in_c2.raw=0;
  in_c3.raw=0;
  in_c4.raw=0;
  in_c5.raw=0;
  GamepadReport rpt_c1, rpt_c2, rpt_c3, rpt_c4, rpt_c5;

  read_c123(&in_c1, &in_c2, &in_c3);

  gpio_put(PIN_C2_SELECT, 0);
  sleep_us(1);

  read_c45(&in_c4, &in_c5);

  gpio_put(PIN_C2_SELECT, 1);
  sleep_us(1);

  /*
  // Start to read SNES controller status.
  gpio_put(PIN_LATCH, 1);
  sleep_us(12);
  gpio_put(PIN_LATCH, 0);

  for (int i = 0 ; i<17; i++ ) {
  
    uint32_t this = ~gpio_get_all();
    uint32_t c1 = this & (1 << PIN_C1_DATA1);
    if (c1 > 0) {
      in_c1.raw |= 1 << i;
    }
    uint32_t c2 = this & (1 << PIN_C2_DATA1);
    if (c2 > 0) {
      in_c2.raw |= 1 << i;
    }
    sleep_us(6); // To avoid garbage reads.
    gpio_put(PIN_CLOCK, 1); // Clock
    sleep_us(6);
    gpio_put(PIN_CLOCK, 0);
    sleep_us(6);

  }
  */

  printf("C1r: %x  C2r: %x  C3r: %x  C4r: %x C5r: %x\n", in_c1.raw, in_c2.raw, in_c3.raw, in_c4.raw, in_c5.raw);
  
  // Getting the hat final value.
  if (in_c1.buttons.UP) {
        if (in_c1.buttons.RIGHT) {
            rpt_c1.hat = 2 ; //  UP RIGHT
        } else if (in_c1.buttons.LEFT) {
            rpt_c1.hat = 8;  //  UP LEFT
        } else {
            rpt_c1.hat = 1;       // UP
        }
    } 
  else if (in_c1.buttons.DOWN) {
        if (in_c1.buttons.RIGHT ) {
            rpt_c1.hat = 4; // DOWN RIGHT
        } else if (in_c1.buttons.LEFT) {
            rpt_c1.hat = 6 ;  // HAT_DOWN_LEFT
        } else {
            rpt_c1.hat = 5 ;       // HAT_DOWN
        }
    } 
  else if (in_c1.buttons.LEFT) {
        rpt_c1.hat = 7;           // HAT_LEFT
    } 
  else if (in_c1.buttons.RIGHT) {
        rpt_c1.hat = 3;          // HAT_RIGHT
    } 
  else {
        rpt_c1.hat = 0 ;         // HAT_CENTER
    }

  rpt_c1.buttons = ((in_c1.raw & 0x0F00) >> 4) | (in_c1.raw & in_c1.raw & 0x000F);
  tud_hid_report(0, &rpt_c1, sizeof(rpt_c1));
}

// Callbacks needed by TinyUSB
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type,
                           uint8_t const* buffer, uint16_t bufsize)
{
  (void)instance;
  (void)report_id;
  (void)report_type;
  (void)buffer;
  (void)bufsize;

}
uint16_t tud_hid_get_report_cb(uint8_t instance,
                                uint8_t report_id,
                                hid_report_type_t report_type,
                                uint8_t* buffer,
                                uint16_t reqlen)
{
  (void)instance;
  (void)report_id;
  (void)report_type;
  (void)buffer;
  (void)reqlen;
  return 0; 
}

// MAIN
int main(void)
{
  board_init();

  printf("pico_snes2usb Debug\n"); // TODO Do something to make debugging optional

  // init device stack on configured roothub port
  tud_init(BOARD_TUD_RHPORT);

  if (board_init_after_tusb) {
    board_init_after_tusb();
  }

  gpio_init(PIN_LATCH);
  gpio_pull_down(PIN_LATCH);
  gpio_set_dir(PIN_LATCH, GPIO_OUT);

  gpio_init(PIN_CLOCK);
  gpio_pull_down(PIN_CLOCK);
  gpio_set_dir(PIN_CLOCK, GPIO_OUT);

  gpio_init(PIN_C1_DATA1);
  gpio_pull_up(PIN_C1_DATA1);
  gpio_set_dir(PIN_C1_DATA1, GPIO_IN);

  gpio_init(PIN_C2_DATA1);
  gpio_pull_up(PIN_C2_DATA1);
  gpio_set_dir(PIN_C2_DATA1, GPIO_IN);

  gpio_init(PIN_C2_DATA2);
  gpio_pull_up(PIN_C2_DATA2);
  gpio_set_dir(PIN_C2_DATA2, GPIO_IN);

  gpio_init(PIN_C2_SELECT);
  // 1 for C2 and C3, 0 for C4 and C5, hence default pull_up and put(1)
  gpio_pull_up(PIN_C2_SELECT);
  gpio_put(PIN_C2_SELECT, 1);
  gpio_set_dir(PIN_C2_SELECT, GPIO_OUT);

  while (1)
  {
    tud_task(); // tinyusb device task
    send_gamepad_report();
    sleep_ms(5);
  }
}
