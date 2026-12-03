/**
 * calc_core.c — Windows-Calculator-style state machine (chain evaluation).
 *
 * "1 + 2 + 3 =" behaves like the Windows standard calculator: every operator
 * collapses the pending operation immediately, so there is no operator
 * precedence. That keeps the state machine small and predictable.
 */
#include "calc_core.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ utils */

void calc_format(double v, char *out, unsigned n)
{
    if (!isfinite(v)) {
        snprintf(out, n, "Error");
        return;
    }

    double a = fabs(v);
    if (a == 0.0) {
        snprintf(out, n, "0");
        return;
    }
    /* very large / very small -> scientific, like the Windows calculator */
    if (a >= 1e12 || a < 1e-9) {
        snprintf(out, n, "%.6e", v);
        return;
    }
    /* integral values keep their digits */
    if (v == floor(v)) {
        snprintf(out, n, "%.0f", v);
        return;
    }
    /* otherwise fixed notation with trailing zeros trimmed */
    char tmp[48];
    snprintf(tmp, sizeof(tmp), "%.9f", v);
    char *dot = strchr(tmp, '.');
    if (dot) {
        char *p = tmp + strlen(tmp) - 1;
        while (p > dot && *p == '0') {
            *p-- = '\0';
        }
        if (p == dot) {
            *p = '\0';
        }
    }
    snprintf(out, n, "%s", tmp);
}

static void entry_set(calc_t *c, const char *s)
{
    snprintf(c->entry, sizeof(c->entry), "%s", s);
    c->dirty = false;
}

static void entry_clear(calc_t *c)
{
    entry_set(c, "0");
}

/* -------------------------------------------------------------- state ops */

void calc_reset(calc_t *c)
{
    memset(c, 0, sizeof(*c));
    entry_clear(c);
    c->expr[0] = '\0';
}

static void entry_digit(calc_t *c, char d)
{
    if (!c->dirty) {
        entry_clear(c);
        c->dirty = true;
    }
    if (strcmp(c->entry, "0") == 0) {
        c->entry[0] = d;
        c->entry[1] = '\0';
        return;
    }
    size_t len = strlen(c->entry);
    if (len + 1 < sizeof(c->entry)) {
        c->entry[len] = d;
        c->entry[len + 1] = '\0';
    }
}

static void entry_dot(calc_t *c)
{
    if (!c->dirty) {
        entry_clear(c);
        c->dirty = true;
    }
    if (strchr(c->entry, '.') != NULL) {
        return;
    }
    size_t len = strlen(c->entry);
    if (len + 1 < sizeof(c->entry)) {
        c->entry[len] = '.';
        c->entry[len + 1] = '\0';
    }
}

static void entry_negate(calc_t *c)
{
    if (strcmp(c->entry, "0") == 0) {
        return;
    }
    if (c->entry[0] == '-') {
        memmove(c->entry, c->entry + 1, strlen(c->entry));   /* includes NUL */
        return;
    }
    size_t len = strlen(c->entry);
    if (len + 2 < sizeof(c->entry)) {
        memmove(c->entry + 1, c->entry, len + 1);
        c->entry[0] = '-';
    }
    c->dirty = true;
}

static void entry_backspace(calc_t *c)
{
    if (!c->dirty) {
        entry_clear(c);
        return;
    }
    size_t len = strlen(c->entry);
    if (len <= 1) {
        entry_clear(c);
        return;
    }
    c->entry[len - 1] = '\0';
    if (strcmp(c->entry, "-") == 0) {
        entry_clear(c);
    }
}

/* collapse the pending operation, result goes into acc/entry */
static void apply_pending(calc_t *c)
{
    if (c->pending == 0) {
        return;
    }
    double cur = atof(c->entry);
    switch (c->pending) {
    case '+': c->acc += cur; break;
    case '-': c->acc -= cur; break;
    case '*': c->acc *= cur; break;
    case '/':
        if (cur == 0.0) {
            c->pending = 0;
            c->error = true;
            return;
        }
        c->acc /= cur;
        break;
    default: break;
    }
    c->pending = 0;
}

static void press_operator(calc_t *c, char op)
{
    if (c->pending != 0) {
        apply_pending(c);
        if (c->error) {
            snprintf(c->expr, sizeof(c->expr), "Cannot divide by zero");
            return;
        }
    } else {
        c->acc = atof(c->entry);
    }

    char buf[24];
    calc_format(c->acc, buf, sizeof(buf));
    entry_set(c, buf);
    c->pending = op;
    snprintf(c->expr, sizeof(c->expr), "%s %c", buf, op);
}

static void press_equal(calc_t *c)
{
    if (c->pending == 0) {
        return;
    }
    double cur = atof(c->entry);
    if (c->pending == '/' && cur == 0.0) {
        c->pending = 0;
        c->error = true;
        snprintf(c->expr, sizeof(c->expr), "Cannot divide by zero");
        return;
    }

    /* keep the full expression visible: "12 + 3 =" */
    size_t n = strlen(c->expr);
    if (n + 2 + strlen(c->entry) < sizeof(c->expr)) {
        snprintf(c->expr + n, sizeof(c->expr) - n, " %s =", c->entry);
    }

    apply_pending(c);
    char buf[24];
    calc_format(c->acc, buf, sizeof(buf));
    entry_set(c, buf);
}

static void press_unary(calc_t *c, int key)
{
    double v = atof(c->entry);
    switch (key) {
    case CALC_KEY_INV:
        if (v == 0.0) {
            c->error = true;
            snprintf(c->expr, sizeof(c->expr), "Cannot divide by zero");
            return;
        }
        v = 1.0 / v;
        break;
    case CALC_KEY_SQR:
        v = v * v;
        break;
    case CALC_KEY_SQRT:
        if (v < 0.0) {
            c->error = true;
            snprintf(c->expr, sizeof(c->expr), "sqrt(%s)", c->entry);
            return;
        }
        v = sqrt(v);
        break;
    case CALC_KEY_PERCENT:
        v = v / 100.0;
        break;
    default:
        return;
    }
    char buf[24];
    calc_format(v, buf, sizeof(buf));
    entry_set(c, buf);
}

/* ------------------------------------------------------------------- API */

void calc_press(calc_t *c, int key)
{
    if (c->error && key != CALC_KEY_C) {
        return;   /* only C clears an error, like the Windows calculator */
    }

    switch (key) {
    case CALC_KEY_C:
        calc_reset(c);
        break;
    case CALC_KEY_CE:
        entry_clear(c);
        break;
    case CALC_KEY_DEL:
        entry_backspace(c);
        break;

    case CALC_KEY_DIV:  press_operator(c, '/'); break;
    case CALC_KEY_MUL:  press_operator(c, '*'); break;
    case CALC_KEY_SUB:  press_operator(c, '-'); break;
    case CALC_KEY_ADD:  press_operator(c, '+'); break;
    case CALC_KEY_EQ:   press_equal(c); break;

    case CALC_KEY_INV:
    case CALC_KEY_SQR:
    case CALC_KEY_SQRT:
    case CALC_KEY_PERCENT:
        press_unary(c, key);
        break;

    case CALC_KEY_NEG: entry_negate(c); break;
    case CALC_KEY_DOT: entry_dot(c); break;

    case CALC_KEY_7: entry_digit(c, '7'); break;
    case CALC_KEY_8: entry_digit(c, '8'); break;
    case CALC_KEY_9: entry_digit(c, '9'); break;
    case CALC_KEY_4: entry_digit(c, '4'); break;
    case CALC_KEY_5: entry_digit(c, '5'); break;
    case CALC_KEY_6: entry_digit(c, '6'); break;
    case CALC_KEY_1: entry_digit(c, '1'); break;
    case CALC_KEY_2: entry_digit(c, '2'); break;
    case CALC_KEY_3: entry_digit(c, '3'); break;
    case CALC_KEY_0: entry_digit(c, '0'); break;

    default:
        break;
    }
}

const char *calc_display(const calc_t *c)
{
    return c->error ? "Error" : c->entry;
}

const char *calc_expression(const calc_t *c)
{
    return c->expr;
}
