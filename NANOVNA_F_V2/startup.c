#include <stdint.h>
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
int main(void);
#ifdef DT_FV2_REVC
#define Reset_Handler start_c   /* the stack is set first, whatever the bootloader left */
__attribute__((used))
#endif
void Reset_Handler(void) {
  uint32_t *s = &_sidata, *d = &_sdata;
  while (d < &_edata) *d++ = *s++;
  for (d = &_sbss; d < &_ebss;) *d++ = 0;
  main();
  for (;;) {}
}
#ifdef DT_FV2_REVC
#undef Reset_Handler
__attribute__((naked)) void Reset_Handler(void) {
  __asm volatile ("cpsid i\n movs r0, #0\n msr control, r0\n isb\n ldr r0, =_estack\n msr msp, r0\n b start_c");
}
#ifdef DT_F1
/* Original NanoVNA-F: an exception nobody asked for (the bootloader can leave one pending, found by
   inksmudge16, issue #52 and pull request #299) is switched off and ignored. Only the real faults,
   exceptions 2 to 10, go to the crash screen. */
void spurious_irq(uint32_t n);
__attribute__((naked)) void Default_Handler(void) {
  __asm volatile ("mrs r0, ipsr\n cmp r0, #11\n bge spurious_irq\n"
                  "mrs r0, msp\n ldr r1, =_estack\n msr msp, r1\n b fault_show");
}
void spurious_irq(uint32_t n) {
  if (n >= 16) {                  /* a peripheral interrupt: switch it off and clear it */
    volatile uint32_t *icer = (volatile uint32_t *)0xE000E180u, *icpr = (volatile uint32_t *)0xE000E280u;
    icer[(n - 16) >> 5] = 1u << ((n - 16) & 31);
    icpr[(n - 16) >> 5] = 1u << ((n - 16) & 31);
  }                               /* 11 to 15: entering the handler already cleared it */
}
#else
__attribute__((naked)) void Default_Handler(void) {
  __asm volatile ("mrs r0, msp\n ldr r1, =_estack\n msr msp, r1\n b fault_show");
}
#endif
#else
void Default_Handler(void) { for (;;) {} }
#endif
#ifdef DT_F1                      /* original NanoVNA-F: SysTick reads the knob on hardware 3.2 (hw.c) */
void SysTick_Handler(void);
__attribute__((section(".isr_vector"), used))
const void *const vectors[16 + 60] = {
  &_estack, (void *)Reset_Handler,
  [2 ... 14] = (void *)Default_Handler,
  [15] = (void *)SysTick_Handler,
  [16 ... 75] = (void *)Default_Handler,
};
#else
__attribute__((section(".isr_vector"), used))
const void *const vectors[16 + 60] = {
  &_estack, (void *)Reset_Handler,
  [2 ... 75] = (void *)Default_Handler,
};
#endif
