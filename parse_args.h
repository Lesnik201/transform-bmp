#include <string.h>

typedef enum { OP_ROTATE_CW, OP_FLIP_H, OP_FLIP_V, OP_INVERT, OP_LIGHTEN, OP_UNKNOWN } Operation;

// объявление и сразу инициализация
static const struct {
    const char *name;
    Operation op;
} operations[] = {
    {"-rotate_cw", OP_ROTATE_CW}, {"-flip_h", OP_FLIP_H},   {"-flip_v", OP_FLIP_V},
    {"-invert", OP_INVERT},       {"-lighten", OP_LIGHTEN},
};

Operation parse_operation(const char *arg) {
    for (size_t i = 0; i < sizeof(operations) / sizeof(operations[0]); i++) {
        if (strcmp(arg, operations[i].name) == 0) {
            return operations[i].op;
        }
    }
    return OP_UNKNOWN;
}