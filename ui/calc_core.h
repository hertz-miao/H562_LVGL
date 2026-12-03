/**
 * calc_core.h — calculator state machine for the Win10 demo UI.
 *
 * Pure C, no LVGL dependency, so it can be unit-tested on the host
 * (see test_calc.c). The UI layer only forwards key presses and reads
 * the two strings back.
 */
#ifndef CALC_CORE_H
#define CALC_CORE_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Key codes: they match the `userData` values attached to the calculator
 * buttons in Win10.eez-project, so the generated C passes them straight in. */
enum {
    CALC_KEY_PERCENT = 0,  /* %   */
    CALC_KEY_CE      = 1,  /* CE  */
    CALC_KEY_C       = 2,  /* C   */
    CALC_KEY_DEL     = 3,  /* DEL */
    CALC_KEY_INV     = 4,  /* 1/x */
    CALC_KEY_SQR     = 5,  /* x^2 */
    CALC_KEY_SQRT    = 6,  /* sqrt*/
    CALC_KEY_DIV     = 7,  /* /   */
    CALC_KEY_7       = 8,
    CALC_KEY_8       = 9,
    CALC_KEY_9       = 10,
    CALC_KEY_MUL     = 11, /* *   */
    CALC_KEY_4       = 12,
    CALC_KEY_5       = 13,
    CALC_KEY_6       = 14,
    CALC_KEY_SUB     = 15, /* -   */
    CALC_KEY_1       = 16,
    CALC_KEY_2       = 17,
    CALC_KEY_3       = 18,
    CALC_KEY_ADD     = 19, /* +   */
    CALC_KEY_NEG     = 20, /* +/- */
    CALC_KEY_0       = 21,
    CALC_KEY_DOT     = 22, /* .   */
    CALC_KEY_EQ      = 23, /* =   */
    CALC_KEY_COUNT   = 24
};

typedef struct {
    char entry[24];    /* value shown on the big line */
    char expr[48];     /* hint line above it       */
    double acc;        /* accumulator              */
    char pending;      /* 0 or '+','-','*','/'     */
    bool dirty;        /* entry typed by the user  */
    bool error;        /* division by zero, ...    */
} calc_t;

void calc_reset(calc_t *c);
void calc_press(calc_t *c, int key);

const char *calc_display(const calc_t *c);
const char *calc_expression(const calc_t *c);

/* exposed for tests */
void calc_format(double v, char *out, unsigned n);

#ifdef __cplusplus
}
#endif

#endif /* CALC_CORE_H */
