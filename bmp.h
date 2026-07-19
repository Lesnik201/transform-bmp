#include <stdint.h>

struct file_header {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
};

struct dib_header {
    uint32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    int32_t row_size_no_pad;
    uint32_t pixel_count;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
};

typedef struct pixel {
    uint8_t B;
    uint8_t G;
    uint8_t R;
} pixel;

typedef struct BMP {
    struct file_header file_header;
    struct dib_header dib_header;
    pixel *pixel_data;
} BMP;

uint16_t read_u16_le(const uint8_t *p);
uint32_t read_u32_le(const uint8_t *p);
int read_bmp_header(FILE *f, BMP *bmp);
void write_u16_le(uint8_t *p, uint16_t value);
void write_u32_le(uint8_t *p, uint32_t value);
void write_bmp_header(const BMP *bmp, uint8_t *buf);
int read_bmp(FILE *f_in, BMP *bmp);
int write_bmp(FILE *f_out, BMP *bmp);