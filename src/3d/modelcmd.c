/** @file modelcmd.c
 *  @brief 3D renderer (lib3d): the small programs that a model carries to show and hide its parts.
 *  @compile optimised
 *
 *  DOS VA 0xc7d84-0xc8678.  A model with a negative polygon count has four blocks: a flag per polygon (nonzero: hidden), its variables,
 *  the program that runs when it is loaded and the one that runs each time it is drawn.  A program is a list of 8-byte commands for a stack
 *  machine; the tests skip the command that follows them, which is a jump.
 *  Hand-written from the original instructions (Watcom 10.0 `-5s -oneatx -s`); tools/src/verify_trek.py compares it with STTNG.OVL.
 */

#include "lib3d.h"

/** The commands of a model's program [asm: the cases of model_commands_run]. */
enum ModelOp {
    OP_INT_VARIABLE = 2000, OP_FLOAT_VARIABLE = 2001,       /* push a variable: the value is its index */
    OP_INT = 2100, OP_FLOAT = 2101,                         /* push a constant */
    OP_SKIP_LESS = 2200, OP_SKIP_LESS_EQUAL, OP_SKIP_GREATER, OP_SKIP_GREATER_EQUAL, OP_SKIP_EQUAL, OP_SKIP_NOT_EQUAL,
    OP_NEGATE = 2300, OP_ADD, OP_SUBTRACT, OP_MULTIPLY, OP_DIVIDE,      /* with a variable on the left the result is stored in it */
    OP_SET = 2305,                                          /* variable = value */
    OP_HIDE = 2306,                                         /* hides as many polygons as the value says; their numbers are on the stack */
    OP_JUMP = 2307,                                         /* by a number of commands */
    OP_END = 2308
};

typedef union ModelValue {
    int i;
    float f;
} ModelValue;

/** @brief A command, a variable or a stack entry, 8 bytes. */
typedef struct ModelCommand {
    int op;                 /**< ModelOp */
    ModelValue v;
} ModelCommand;

/** @brief A value the game wants to give a model's variable before the program runs. */
typedef struct ModelSetting {
    int variable;
    ModelValue v;
} ModelSetting;

enum { SETTINGS_MAX = 100, STACK_MAX = 200 };

int g_model_stack_top = 0;                      /**< DOS 0x1888a4: entries left on the stack by the last program; nothing reads it [asm] */
int g_model_setting_count = 0;                  /**< DOS 0x1888a8: entries of g_model_settings; the game never adds one [asm] */
ModelSetting g_model_settings[SETTINGS_MAX];    /**< DOS 0x260644 */
ModelCommand g_model_stack[STACK_MAX];          /**< DOS 0x260964 */
char *g_model_hidden;                           /**< DOS 0x260fa4: the flags of the polygons */
ModelCommand *g_model_variables;                /**< DOS 0x260fa8 */
ModelCommand *g_model_program;                  /**< DOS 0x260fac */

/** A test on two values: when it holds, the next command is skipped. */
#define COMPARE(x, y) \
    switch (p->op) { \
    case OP_SKIP_LESS:          if (x < y) p++; break; \
    case OP_SKIP_LESS_EQUAL:    if (x <= y) p++; break; \
    case OP_SKIP_GREATER:       if (x > y) p++; break; \
    case OP_SKIP_GREATER_EQUAL: if (x >= y) p++; break; \
    case OP_SKIP_EQUAL:         if (x == y) p++; break; \
    case OP_SKIP_NOT_EQUAL:     if (x != y) p++; break; \
    }

#define CALCULATE(x, y) \
    switch (p->op) { \
    case OP_ADD:      x += y; break; \
    case OP_SUBTRACT: x -= y; break; \
    case OP_MULTIPLY: x *= y; break; \
    case OP_DIVIDE:   x /= y; break; \
    }

/** The right-hand value: that of a variable when the entry is one of the kind `variable_op`. */
#define RIGHT_VALUE(variable_op) \
    if (b.op == variable_op) \
        y = g_model_variables[b.v.i].v; \
    else \
        y = b.v;

/** @brief Run one of a model's programs.
 *  @param blocks its four blocks (see the file comment)
 *  @param draw 0 the program for loading, else the one for drawing
 *  @note DOS VA 0xc7d84 [asm]. */
void model_commands_run(void **blocks, int draw)
{
    int count;
    ModelCommand a;
    ModelCommand b;
    int n;
    ModelValue variable;
    ModelValue x;
    ModelCommand *p;
    ModelSetting *setting;
    ModelValue y;
    void *program;
    int hidden;
    ModelValue value;

    g_model_hidden = *blocks++;
    g_model_variables = *blocks++;
    g_model_program = *blocks++;
    if (draw) {
        if (g_model_setting_count > 0) {
            setting = g_model_settings;
            while (g_model_setting_count--) {
                p = &g_model_variables[setting->variable];
                if (p->op == OP_INT_VARIABLE)
                    p->v.i = setting->v.i;
                else
                    p->v.f = setting->v.f;
                setting++;
            }
        }
        program = *blocks;
        g_model_program = program;
    }
    p = g_model_program;
    n = 0;
    while (p->op != OP_END) {
        switch (p->op) {
        case OP_INT_VARIABLE:
        case OP_FLOAT_VARIABLE:
        case OP_INT:
        case OP_FLOAT:
            g_model_stack[n++] = *p;
            break;
        case OP_SKIP_LESS:
        case OP_SKIP_LESS_EQUAL:
        case OP_SKIP_GREATER:
        case OP_SKIP_GREATER_EQUAL:
        case OP_SKIP_EQUAL:
        case OP_SKIP_NOT_EQUAL:
            n--;
            b = g_model_stack[n];
            n--;
            a = g_model_stack[n];
            if (a.op == OP_INT) {
                x = a.v;
                if (b.op == OP_INT_VARIABLE) {
                    variable = g_model_variables[b.v.i].v;
                    y = variable;
                } else
                    y = b.v;
                COMPARE(x.i, y.i)
            } else if (a.op == OP_INT_VARIABLE) {
                x = g_model_variables[a.v.i].v;
                RIGHT_VALUE(OP_INT_VARIABLE)
                COMPARE(x.i, y.i)
            } else if (a.op == OP_FLOAT) {
                x = a.v;
                y = b.op == OP_FLOAT_VARIABLE ? g_model_variables[b.v.i].v : b.v;
                COMPARE(x.f, y.f)
            } else if (a.op == OP_FLOAT_VARIABLE) {
                x = g_model_variables[a.v.i].v;
                RIGHT_VALUE(OP_FLOAT_VARIABLE)
                COMPARE(x.f, y.f)
            }
            break;
        case OP_NEGATE:
            a = g_model_stack[--n];
            if (a.op == OP_INT) {
                a.v.i = -a.v.i;
            } else if (a.op == OP_FLOAT) {
                a.v.f = -a.v.f;
            } else if (a.op == OP_INT_VARIABLE) {
                x = g_model_variables[a.v.i].v;
                g_model_variables[a.v.i].v.i = -x.i;
            } else if (a.op == OP_FLOAT_VARIABLE) {
                x = g_model_variables[a.v.i].v;
                g_model_variables[a.v.i].v.f = -x.f;
            }
            g_model_stack[n++] = a;
            break;
        case OP_ADD:
        case OP_SUBTRACT:
        case OP_MULTIPLY:
        case OP_DIVIDE:
            n--;
            b = g_model_stack[n];
            n--;
            a = g_model_stack[n];
            if (a.op == OP_INT) {
                x = a.v;
                RIGHT_VALUE(OP_INT_VARIABLE)
                CALCULATE(x.i, y.i)
                a.v = x;
            } else if (a.op == OP_INT_VARIABLE) {
                value = g_model_variables[a.v.i].v;
                x = value;
                RIGHT_VALUE(OP_INT_VARIABLE)
                CALCULATE(x.i, y.i)
                g_model_variables[a.v.i].v = x;
            } else if (a.op == OP_FLOAT) {
                x = a.v;
                RIGHT_VALUE(OP_FLOAT_VARIABLE)
                CALCULATE(x.f, y.f)
                a.v = x;
            } else if (a.op == OP_FLOAT_VARIABLE) {
                x = g_model_variables[a.v.i].v;
                y = b.op == OP_FLOAT_VARIABLE ? g_model_variables[b.v.i].v : b.v;
                CALCULATE(x.f, y.f)
                g_model_variables[a.v.i].v = x;
            }
            g_model_stack[n++] = a;
            break;
        case OP_SET:
            n--;
            b = g_model_stack[n];
            n--;
            a = g_model_stack[n];
            if (a.op == OP_INT_VARIABLE) {
                if (b.op == OP_INT_VARIABLE)
                    x = g_model_variables[b.v.i].v;
                else
                    x = b.v;
                g_model_variables[a.v.i].v = x;
            } else if (a.op == OP_FLOAT_VARIABLE) {
                if (b.op == OP_FLOAT_VARIABLE)
                    x = g_model_variables[b.v.i].v;
                else
                    x = b.v;
                g_model_variables[a.v.i].v = x;
            }
            break;
        case OP_HIDE:
            hidden = p->v.i;
            count = hidden;
            while (count--) {
                a = g_model_stack[--n];
                g_model_hidden[a.v.i] = 1;
            }
            break;
        case OP_JUMP:
            p += p->v.i;
            p--;
            break;
        }
        p++;
    }
    g_model_setting_count = 0;
    g_model_stack_top = n;
}

/** @brief Forgets the settings that wait for the next model.  @note DOS VA 0xc8670 [asm], 9 bytes. */
void model_settings_clear(void)
{
    g_model_setting_count = 0;
}
