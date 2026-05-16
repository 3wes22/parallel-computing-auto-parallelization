export uniform double mandelbrot_ispc(uniform int n, uniform int max_iter) {
    uniform double total = 0.0;

    foreach (y = 0 ... n, x = 0 ... n) {
        double cr = -2.0 + 3.0 * (double)x / (double)n;
        double ci = -1.5 + 3.0 * (double)y / (double)n;
        double zr = 0.0;
        double zi = 0.0;
        int iter = 0;
        while (zr * zr + zi * zi <= 4.0 && iter < max_iter) {
            double next_r = zr * zr - zi * zi + cr;
            zi = 2.0 * zr * zi + ci;
            zr = next_r;
            iter += 1;
        }
        total += (double)iter;
    }

    return total;
}

export uniform double matmul_ispc(uniform int n) {
    uniform double total = 0.0;

    foreach (i = 0 ... n, j = 0 ... n) {
        double sum = 0.0;
        for (uniform int k = 0; k < n; k += 1) {
            double a = 0.01 * (double)(((i * n + k) % 97) + 1);
            double b = 0.02 * (double)(((k * n + j) % 97) + 1);
            sum += a * b;
        }
        total += sum;
    }

    return total;
}

export uniform double stencil_ispc(uniform int n) {
    uniform double total = 0.0;

    foreach (i = 1 ... n - 1, j = 1 ... n - 1) {
        int idx = i * n + j;
        double center = 0.001 * (double)((idx % 97) + 1);
        double left = 0.001 * (double)(((idx - 1) % 97) + 1);
        double right = 0.001 * (double)(((idx + 1) % 97) + 1);
        double up = 0.001 * (double)(((idx - n) % 97) + 1);
        double down = 0.001 * (double)(((idx + n) % 97) + 1);
        total += 0.2 * (center + left + right + up + down);
    }

    return total;
}

export uniform double vector_reduce_ispc(uniform int count) {
    uniform double total = 0.0;

    foreach (i = 0 ... count) {
        double value = 0.001 * (double)((i % 97) + 1);
        total += value;
    }

    return total;
}
