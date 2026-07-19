#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "bmp.h"

uint16_t read_u16_le(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }

uint32_t read_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int read_bmp_header(FILE *f, BMP *bmp) {
    uint8_t buf[54];
    if (fread(buf, 1, 54, f) != 54)
        return -1;

    bmp->file_header.bfType = read_u16_le(buf + 0);
    bmp->file_header.bfSize = read_u32_le(buf + 2);
    bmp->file_header.bfReserved1 = read_u16_le(buf + 6);
    bmp->file_header.bfReserved2 = read_u16_le(buf + 8);
    bmp->file_header.bfOffBits = read_u32_le(buf + 10);

    bmp->dib_header.biSize = read_u32_le(buf + 14);
    bmp->dib_header.biWidth = (int32_t)read_u32_le(buf + 18);
    bmp->dib_header.biHeight = (int32_t)read_u32_le(buf + 22);
    bmp->dib_header.biPlanes = read_u16_le(buf + 26);
    bmp->dib_header.biBitCount = read_u16_le(buf + 28);
    bmp->dib_header.biCompression = read_u32_le(buf + 30);
    bmp->dib_header.biSizeImage = read_u32_le(buf + 34);
    bmp->dib_header.biXPelsPerMeter = (int32_t)read_u32_le(buf + 38);
    bmp->dib_header.biYPelsPerMeter = (int32_t)read_u32_le(buf + 42);
    bmp->dib_header.biClrUsed = read_u32_le(buf + 46);
    bmp->dib_header.biClrImportant = read_u32_le(buf + 50);

    return 0;
}

void write_u16_le(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)(value & 0xFF);
    p[1] = (uint8_t)((value >> 8) & 0xFF);
}

void write_u32_le(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value & 0xFF);
    p[1] = (uint8_t)((value >> 8) & 0xFF);
    p[2] = (uint8_t)((value >> 16) & 0xFF);
    p[3] = (uint8_t)((value >> 24) & 0xFF);
}

void write_bmp_header(const BMP *bmp, uint8_t *buf) {
    // file_header (14 байт)
    write_u16_le(buf + 0, bmp->file_header.bfType);
    write_u32_le(buf + 2, (uint32_t)bmp->file_header.bfSize);
    write_u16_le(buf + 6, bmp->file_header.bfReserved1);
    write_u16_le(buf + 8, bmp->file_header.bfReserved2);
    write_u32_le(buf + 10, (uint32_t)bmp->file_header.bfOffBits);

    // dib_header (40 байт)
    write_u32_le(buf + 14, (uint32_t)bmp->dib_header.biSize);
    write_u32_le(buf + 18, (uint32_t)bmp->dib_header.biWidth);
    write_u32_le(buf + 22, (uint32_t)bmp->dib_header.biHeight);
    write_u16_le(buf + 26, bmp->dib_header.biPlanes);
    write_u16_le(buf + 28, bmp->dib_header.biBitCount);
    write_u32_le(buf + 30, (uint32_t)bmp->dib_header.biCompression);
    write_u32_le(buf + 34, (uint32_t)bmp->dib_header.biSizeImage);
    write_u32_le(buf + 38, (uint32_t)bmp->dib_header.biXPelsPerMeter);
    write_u32_le(buf + 42, (uint32_t)bmp->dib_header.biYPelsPerMeter);
    write_u32_le(buf + 46, (uint32_t)bmp->dib_header.biClrUsed);
    write_u32_le(buf + 50, (uint32_t)bmp->dib_header.biClrImportant);
}

int read_bmp(FILE *f_in, BMP *bmp) {
    if (0 != read_bmp_header(f_in, bmp)) {
        perror("read_bmp_header");
        return 1;
    }

    int32_t row_size_no_pad = bmp->dib_header.biWidth * (bmp->dib_header.biBitCount / 8);
    bmp->dib_header.row_size_no_pad = row_size_no_pad;
    int32_t row_size_pad = ((row_size_no_pad + 3) / 4) * 4;
    int32_t padding = row_size_pad - row_size_no_pad;

    int height = bmp->dib_header.biHeight < 0 ? -bmp->dib_header.biHeight : bmp->dib_header.biHeight;
    bmp->dib_header.pixel_count = bmp->dib_header.biWidth * height;

    uint8_t *pixel_data = malloc(row_size_no_pad * height);
    if (pixel_data == NULL) {
        perror("malloc pixel_data");
        return 1;
    }

    uint8_t *cursor = pixel_data;
    for (size_t i = 0; i < (size_t)(height); i++) {
        size_t read = fread(cursor, 1, row_size_no_pad, f_in);
        if (read != (size_t)row_size_no_pad) {
            perror("fread pixel_data");
            free(pixel_data);
            return 1;
        }
        if (padding > 0 && fseek(f_in, padding, SEEK_CUR) != 0) {
            perror("fseek");
            return 1;
        }
        cursor += row_size_no_pad;
    }

    bmp->pixel_data = (pixel *)pixel_data;

    return 0;
}

int write_bmp(FILE *f_out, BMP *bmp) {
    uint8_t buf[54];
    write_bmp_header(bmp, buf);

    if (fwrite(buf, 1, 54, f_out) != 54) {
        perror("write_bmp_header");
        return 1;
    }
    int32_t row_size_no_pad = bmp->dib_header.biWidth * (bmp->dib_header.biBitCount / 8);
    int32_t row_size_pad = ((row_size_no_pad + 3) / 4) * 4;
    int32_t padding = row_size_pad - row_size_no_pad;

    int height = bmp->dib_header.biHeight < 0 ? -bmp->dib_header.biHeight : bmp->dib_header.biHeight;
    uint8_t *cursor = (uint8_t *)bmp->pixel_data;
    uint8_t zero_byte = 0x00;
    for (size_t i = 0; i < (size_t)height; i++) {
        if (fwrite(cursor, 1, row_size_no_pad, f_out) != (size_t)row_size_no_pad) {
            perror("write_bmp_pixel_data");
            return 1;
        }
        for (size_t j = 0; j < (size_t)padding; j++) {
            if (fwrite(&zero_byte, 1, 1, f_out) != 1) {
                perror("write_bmp_pixel_data");
                return 1;
            }
        }
        cursor += row_size_no_pad;
    }

    return 0;
}