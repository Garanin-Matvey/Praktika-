#include <stdio.h>
#include <math.h>

#define IMAGE_WIDTH 1920
#define IMAGE_HEIGHT 1080
#define SEGMENTS 100
#define SIGMA 0.18f

struct point_f {
    float x_;
    float y_;
};

struct color {
    float r_, g_, b_;
};

struct cube_bezier_curve {
    struct color curve_color_;
    struct point_f point_[4];
};

struct point_f get_bezier_point(float t, const struct cube_bezier_curve* curve) {
    struct point_f result;
    float u = 1.0f - t;

    result.x_ = u * u * u * curve->point_[0].x_ +
        3.0f * u * u * t * curve->point_[1].x_ +
        3.0f * u * t * t * curve->point_[2].x_ +
        t * t * t * curve->point_[3].x_;

    result.y_ = u * u * u * curve->point_[0].y_ +
        3.0f * u * u * t * curve->point_[1].y_ +
        3.0f * u * t * t * curve->point_[2].y_ +
        t * t * t * curve->point_[3].y_;

    return result;
}

float distance(const struct point_f* point_u, const struct point_f* point_v) {
    float dx = point_u->x_ - point_v->x_;
    float dy = point_u->y_ - point_v->y_;
    return sqrtf(dx * dx + dy * dy);
}

struct color get_color(const struct point_f* point,
    const struct point_f bezier_curve_points[],
    const struct color* bezier_curve_color,
    int segments) {
    struct color result;

    // Вычисляем минимальное расстояние до кривой Безье
    float min_dist = 1000.0f;
    for (int i = 0; i < segments; i++) {
        float dist = distance(point, &bezier_curve_points[i]);
        if (dist < min_dist) {
            min_dist = dist;
        }
    }

    // ===== ВАШ ФИОЛЕТОВО-ГОЛУБОЙ ГРАДИЕНТ =====
    // Верх: тёмно-фиолетовый (0.25, 0.05, 0.35)
    // Низ: сине-голубой (0.10, 0.30, 0.60)
    float gradient_factor = point->y_; // 0 - верх, 1 - низ

    struct color top_color = { 0.25f, 0.05f, 0.35f };    // Фиолетовый
    struct color bottom_color = { 0.10f, 0.30f, 0.60f }; // Голубой

    // Плавный переход между цветами
    struct color background_color;
    background_color.r_ = top_color.r_ * (1.0f - gradient_factor) + bottom_color.r_ * gradient_factor;
    background_color.g_ = top_color.g_ * (1.0f - gradient_factor) + bottom_color.g_ * gradient_factor;
    background_color.b_ = top_color.b_ * (1.0f - gradient_factor) + bottom_color.b_ * gradient_factor;

    // Эффект свечения (Гаусс)
    float weight = expf(-(min_dist * min_dist) / (2.0f * SIGMA * SIGMA));

    // Цвет свечения (светло-голубой с фиолетовым)
    struct color glow_color = { 0.30f, 0.60f, 1.00f };

    // Смешиваем фон со свечением
    result.r_ = background_color.r_ * (1.0f - weight) + glow_color.r_ * weight;
    result.g_ = background_color.g_ * (1.0f - weight) + glow_color.g_ * weight;
    result.b_ = background_color.b_ * (1.0f - weight) + glow_color.b_ * weight;

    // Ограничиваем значения
    if (result.r_ > 1.0f) result.r_ = 1.0f;
    if (result.g_ > 1.0f) result.g_ = 1.0f;
    if (result.b_ > 1.0f) result.b_ = 1.0f;
    if (result.r_ < 0.0f) result.r_ = 0.0f;
    if (result.g_ < 0.0f) result.g_ = 0.0f;
    if (result.b_ < 0.0f) result.b_ = 0.0f;

    return result;
}

int main() {
    struct cube_bezier_curve curve;

    // Цвет кривой (яркий голубой)
    curve.curve_color_.r_ = 0.10f;
    curve.curve_color_.g_ = 0.40f;
    curve.curve_color_.b_ = 0.90f;

    // Контрольные точки
    curve.point_[0].x_ = 0.05f;  curve.point_[0].y_ = 0.85f;
    curve.point_[1].x_ = 0.25f;  curve.point_[1].y_ = 0.35f;
    curve.point_[2].x_ = 0.75f;  curve.point_[2].y_ = 0.65f;
    curve.point_[3].x_ = 0.95f;  curve.point_[3].y_ = 0.20f;

    // Вычисляем точки кривой
    struct point_f bezier_points[SEGMENTS];
    for (int i = 0; i < SEGMENTS; i++) {
        float t = (float)i / (SEGMENTS - 1);
        bezier_points[i] = get_bezier_point(t, &curve);
    }

    // Создаём файл
    FILE* file = fopen("render.ppm", "w");
    if (file == NULL) {
        printf("Ошибка при создании файла!\n");
        return 1;
    }

    // Заголовок PPM
    fprintf(file, "P3\n");
    fprintf(file, "%d %d\n", IMAGE_WIDTH, IMAGE_HEIGHT);
    fprintf(file, "255\n");

    // Генерируем изображение
    for (int y = 0; y < IMAGE_HEIGHT; y++) {
        for (int x = 0; x < IMAGE_WIDTH; x++) {
            struct point_f pixel;
            pixel.x_ = (float)x / (IMAGE_WIDTH - 1);
            pixel.y_ = (float)y / (IMAGE_HEIGHT - 1);

            struct color pixel_color = get_color(&pixel, bezier_points, &curve.curve_color_, SEGMENTS);

            int r = (int)(pixel_color.r_ * 255.0f);
            int g = (int)(pixel_color.g_ * 255.0f);
            int b = (int)(pixel_color.b_ * 255.0f);

            fprintf(file, "%d %d %d ", r, g, b);
        }
        fprintf(file, "\n");
    }

    fclose(file);
    printf("Изображение успешно сгенерировано в файле render.ppm\n");
    printf("Размер: %dx%d пикселей\n", IMAGE_WIDTH, IMAGE_HEIGHT);
    printf("\nЦветовая схема:\n");
    printf("  Верхний цвет: RGB(64, 13, 89) - тёмно-фиолетовый\n");
    printf("  Нижний цвет:  RGB(26, 77, 153) - сине-голубой\n");
    printf("  Цвет кривой:   RGB(26, 102, 230) - яркий голубой\n");
    printf("  Цвет свечения: RGB(77, 153, 255) - светло-голубой\n");

    return 0;
}