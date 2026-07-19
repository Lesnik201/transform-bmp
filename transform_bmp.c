#include <stdio.h>
#include <stdlib.h>

#include "bmp.h"
#include "parse_args.h"

// Повернуть на 90° по часовой стрелке
int rotate_cw(BMP *bmp);
// Отразить изображение по горизонтали (слева направо);
int flip_h(BMP *bmp);
// Отразить изображение по вертикали (сверху вниз);
int flip_v(BMP *bmp);
// Инвертирование цветов изображения
int invert(BMP *bmp);
// Увеличить яркость на 25% с насыщением
int lighten(BMP *bmp);
/*
Валидация изображения
bfType == 'BM'
biBitCount == 24
biCompression == 0
*/
int validate_bmp(BMP *bmp);

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <input-file-name> <output-file-name> [-operation]\n", argv[0]);
        return EXIT_FAILURE;
    }

    Operation op = parse_operation(argv[3]);
    if (op == OP_UNKNOWN) {
        fprintf(stderr, "Usage: %s <input> <output> <operation>\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *f_read = fopen(argv[1], "rb");
    if (f_read == NULL) {
        perror("Input file open");
        return 1;
    }

    BMP bmp;
    if (0 != read_bmp(f_read, &bmp)) {
        fprintf(stderr, "read_bmp failed.\n");
        fclose(f_read);
        return EXIT_FAILURE;
    }

    if (0 != validate_bmp(&bmp)) {
        fprintf(stderr, "Wrong input format.\n");
        fclose(f_read);
        free(bmp.pixel_data);
        return EXIT_FAILURE;
    }

    FILE *f_write = fopen(argv[2], "wb");
    if (f_write == NULL) {
        perror("Output file open");
        fclose(f_read);
        free(bmp.pixel_data);
        return EXIT_FAILURE;
    }

    switch (op) {
    case OP_ROTATE_CW:
        if (0 != rotate_cw(&bmp)) {
            fprintf(stderr, "rotate_cw failed\n");
            goto fail;
        }
        if (0 != write_bmp(f_write, &bmp)) {
            fprintf(stderr, "write_bmp rotate_cw failed\n");
            goto fail;
        }
        break;
    case OP_FLIP_H:
        flip_h(&bmp);
        if (0 != write_bmp(f_write, &bmp)) {
            fprintf(stderr, "flip_h rotate_cw failed\n");
            goto fail;
        }
        break;
    case OP_FLIP_V:
        flip_v(&bmp);
        if (0 != write_bmp(f_write, &bmp)) {
            fprintf(stderr, "flip_v rotate_cw failed\n");
            goto fail;
        }
        break;
    case OP_INVERT:
        invert(&bmp);
        if (0 != write_bmp(f_write, &bmp)) {
            fprintf(stderr, "invert rotate_cw failed\n");
            goto fail;
        }
        break;
    case OP_LIGHTEN:
        lighten(&bmp);
        if (0 != write_bmp(f_write, &bmp)) {
            fprintf(stderr, "lighten rotate_cw failed\n");
            goto fail;
        }
        break;
    }

    fclose(f_read);
    fclose(f_write);
    free(bmp.pixel_data);
    return EXIT_SUCCESS;

fail:
    fclose(f_read);
    fclose(f_write);
    free(bmp.pixel_data);
    return EXIT_FAILURE;
}

int validate_bmp(BMP *bmp) {
    if (24 != bmp->dib_header.biBitCount) {
        fprintf(stderr, "Bit Count must be 24, not %d.\n", bmp->dib_header.biBitCount);
        return 1;
    }

    if (0 != bmp->dib_header.biCompression) {
        fprintf(stderr, "Compression must be 0, not %d.\n", bmp->dib_header.biCompression);
        return 1;
    }

    if (bmp->file_header.bfType != 0x4D42) {
        fprintf(stderr, "Type must be BM.\n");
        return 1;
    }

    return 0;
}

int rotate_cw(BMP *bmp) {
    int height = bmp->dib_header.biHeight < 0 ? -bmp->dib_header.biHeight : bmp->dib_header.biHeight;
    int width = bmp->dib_header.biWidth;

    pixel *buffer = malloc(bmp->dib_header.pixel_count * sizeof(pixel));
    if (buffer == NULL) {
        perror("malloc rotate_cw");
        return 1;
    }

    for (int i = 0; i < width; i++) {
        for (int j = 0; j < height; j++) {
            buffer[i * height + j] = bmp->pixel_data[j * width + (width - 1 - i)];
        }
    }

    int32_t tmp = bmp->dib_header.biWidth;
    bmp->dib_header.biWidth = height;
    bmp->dib_header.biHeight = tmp;

    bmp->dib_header.row_size_no_pad = bmp->dib_header.biWidth * (bmp->dib_header.biBitCount / 8);
    memcpy(bmp->pixel_data, buffer, bmp->dib_header.pixel_count * sizeof(pixel));

    free(buffer);

    return 0;
}

int flip_h(BMP *bmp) {
    int height = bmp->dib_header.biHeight < 0 ? -bmp->dib_header.biHeight : bmp->dib_header.biHeight;
    int width = bmp->dib_header.biWidth;

    for (int row = 0; row < height; row++) {
        pixel *row_ptr = bmp->pixel_data + row * width;
        for (int col = 0; col < width / 2; col++) {
            pixel tmp = row_ptr[col];
            row_ptr[col] = row_ptr[width - 1 - col];
            row_ptr[width - 1 - col] = tmp;
        }
    }
    return 0;
}

int flip_v(BMP *bmp) {
    int height = bmp->dib_header.biHeight < 0 ? -bmp->dib_header.biHeight : bmp->dib_header.biHeight;
    int width = bmp->dib_header.biWidth;

    for (int j = 0; j < height / 2; j++) {
        pixel *top_row = bmp->pixel_data + j * width;
        pixel *bottom_row = bmp->pixel_data + (height - 1 - j) * width;
        for (int col = 0; col < width; col++) {
            pixel tmp = top_row[col];
            top_row[col] = bottom_row[col];
            bottom_row[col] = tmp;
        }
    }
    return 0;
}

int invert(BMP *bmp) {
    for (size_t i = 0; i < bmp->dib_header.pixel_count; i++) {
        bmp->pixel_data[i].B = 255 - bmp->pixel_data[i].B;
        bmp->pixel_data[i].G = 255 - bmp->pixel_data[i].G;
        bmp->pixel_data[i].R = 255 - bmp->pixel_data[i].R;
    }

    return 0;
}

int lighten(BMP *bmp) {
    for (size_t i = 0; i < bmp->dib_header.pixel_count; i++) {
        int new_B = 1.25 * bmp->pixel_data[i].B;
        if (new_B > 255) {
            new_B = 255;
        }
        int new_G = 1.25 * bmp->pixel_data[i].G;
        if (new_G > 255) {
            new_G = 255;
        }
        int new_R = 1.25 * bmp->pixel_data[i].R;
        if (new_R > 255) {
            new_R = 255;
        }

        pixel new_pixel = {(uint8_t)new_B, (uint8_t)new_G, (uint8_t)new_R};

        bmp->pixel_data[i] = new_pixel;
    }

    return 0;
}