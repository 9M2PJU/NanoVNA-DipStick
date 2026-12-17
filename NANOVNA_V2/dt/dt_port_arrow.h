/*
 * The calibration wizard's picture of the ports, for the Zeenko SAA-2N.
 * Included by dt_screens.c when DT_HOST_PORT_ARROW is defined, in place of
 * DipStick's H4 picture (ports on the short top edge). On the SAA-2N, held the
 * way DipStick draws it, both SMA ports are on the right-hand long side:
 * PORT 1 (S11) is the lower one, PORT 2 the upper one.
 * Defines port_arrow() and DT_PORT1_HINT, drawn in the band above y = 92.
 * GPL v3 or later.
 */
#define DT_PORT1_HINT "Screw the OPEN onto PORT 1, the lower connector on the right side. Finger-tight is enough."
static void port_arrow(void) {
  dt_text(18, 22, &dt_font_big, T->accent_text, DT_LEFT, "PORT 1");
  dt_text(18, 50, &dt_font_small, T->muted, DT_LEFT, "S11 " MDOT " lower port, right side");
  dt_text(18, 66, &dt_font_small, T->muted, DT_LEFT, "PORT 2 (upper) is not used");
  // the unit, upright, with its screen
  dt_frame(232, 6, 44, 80, 2, T->border);
  dt_rect(238, 12, 32, 52, T->panel);
  // PORT 2 (upper, not used) and PORT 1 (lower) sticking out of the right side
  dt_rect(276, 22, 9, 10, T->border);
  dt_rect(276, 58, 9, 10, T->accent);
  // arrow pointing left at PORT 1
  static const int16_t arrow[] = {288, 63, 300, 51, 300, 58, 314, 58, 314, 68, 300, 68, 300, 75};
  dt_poly(arrow, 7, T->accent);
}
