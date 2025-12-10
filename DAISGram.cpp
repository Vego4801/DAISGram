#include <iostream>
#include <string>

#include "dais_exc.h"
#include "tensor.h"
#include "libbmp.h"
#include "DAISGram.h"

using namespace std;

/**
 * Load a bitmap from file
 *
 * @param filename String containing the path of the file
 */
void DAISGram::load_image(string filename) {
    BmpImg img = BmpImg();

    img.read(filename.c_str());

    const int h = img.get_height();
    const int w = img.get_width();

    data = Tensor(h, w, 3, 0.0);

    for (int i = 0; i < img.get_height(); i++) {
        for (int j = 0; j < img.get_width(); j++) {
            data(i, j, 0) = (float) img.red_at(j, i);
            data(i, j, 1) = (float) img.green_at(j, i);
            data(i, j, 2) = (float) img.blue_at(j, i);
        }
    }
}


/**
 * Save a DAISGram object to a bitmap file.
 *
 * Data is clamped to 0,255 before saving it.
 *
 * @param filename String containing the path where to store the image.
 */
void DAISGram::save_image(string filename) {

    data.clamp(0, 255);

    BmpImg img = BmpImg(getCols(), getRows());

    img.init(getCols(), getRows());

    for (int i = 0; i < getRows(); i++) {
        for (int j = 0; j < getCols(); j++) {
            img.set_pixel(j, i, (unsigned char) data(i, j, 0), (unsigned char) data(i, j, 1),
                          (unsigned char) data(i, j, 2));
        }
    }

    img.write(filename);

}


/**
 * Generate Random Image
 *
 * Generate a random image from nois
 *
 * @param h height of the image
 * @param w width of the image
 * @param d number of channels
 * @return returns a new DAISGram containing the generated image.
 */
void DAISGram::generate_random(int h, int w, int d) {
    data = Tensor(h, w, d, 0.0);
    data.init_random(128, 50);
    data.rescale(255);
}

// PIETRO
DAISGram::DAISGram() {
}

// PIETRO
DAISGram::~DAISGram() {
    // Non è necessario specificare nulla. Il distruttore di Tensor viene invocato automaticamente
}

int DAISGram::getRows() {
    return data.rows();
}

int DAISGram::getCols() {
    return data.cols();
}

int DAISGram::getDepth() {
    return data.depth();
}

// THOMAS
DAISGram DAISGram::brighten(float bright) {
    DAISGram result;
    result.data = data + bright;

    // Clamping the result tensor
    result.data.clamp(0, 255);

    return result;
}

// MATTIA
DAISGram DAISGram::grayscale() {
    DAISGram ret;
    // Creo tensore con le stesse dimensioni di quello originale
    ret.data = Tensor(getRows(), getCols(), getDepth(), 0);

    // Ciclo su righe e colonne
    for (int i = 0; i < getRows(); i++) {
        for (int j = 0; j < getCols(); j++) {
            float sum{0};
            // Per ogni canale, sommo il suo valore
            for (int k = 0; k < getDepth(); k++) {
                sum += data(i, j, k);
            }

            float mean = sum / getDepth(); // Calcolo la media
            for (int k = 0; k < getDepth(); k++) {
                ret.data(i, j, k) = mean; // Assegno il valore medio ad ogni canale
            }
        }
    }

    return ret;
}

// PIETRO
DAISGram DAISGram::warhol() {
    // Creo 3 copie dello stesso tensore
    Tensor alto_dx = Tensor(data);
    Tensor basso_sx = Tensor(data);
    Tensor basso_dx = Tensor(data);

    for (int i = 0; i < getRows(); i++) {
        for (int j = 0; j < getCols(); j++) {
            float r{data.operator()(i, j, 0)};
            float g{data.operator()(i, j, 1)};
            float b{data.operator()(i, j, 2)};

            // Scambio verde con rosso
            alto_dx(i, j, 0) = g;
            alto_dx(i, j, 1) = r;

            // Scambio blu con verde
            basso_sx(i, j, 1) = b;
            basso_sx(i, j, 2) = g;

            // Scambio blu con rosso
            basso_dx(i, j, 0) = b;
            basso_dx(i, j, 2) = r;
        }
    }

    // Concateno le immagini per formare l'immagine finale
    DAISGram ret;
    ret.data = data.concat(alto_dx, 1).concat(basso_sx.concat(basso_dx, 1), 0);

    return ret;
}

// THOMAS
DAISGram DAISGram::sharpen() {
    DAISGram result;
    Tensor filter(3, 3, getDepth());

    // Creating filter
    for (int i = 0; i < filter.rows(); i++) {
        for (int j = 0; j < filter.cols(); j++) {
            for (int k = 0; k < filter.depth(); k++) {
                if ((3 * i + j) % 2 != 0) {
                    filter(i, j, k) = -1;
                } else {
                    filter(i, j, k) = (i == 1 and j == 1) ? 5 : 0;
                }
            }
        }
    }

    // Convolving the image with the filter
    result.data = data.convolve(filter);

    // Clamping the result tensor
    result.data.clamp(0, 255);

    return result;
}

// MATTIA
DAISGram DAISGram::emboss() {
    Tensor filter(3, 3, getDepth());
    DAISGram result;

    for (int i = 0; i < filter.rows(); i++) {
        for (int j = 0; j < filter.cols(); j++) {
            for (int k = 0; k < filter.depth(); k++) {

                if (i == 0 && j == 0) { filter(i, j, k) = -2; }

                else if (i == 1 && j >= 1) { filter(i, j, k) = 1; }

                else if ((i == 0 && j == 2) || (i == 2 && j == 0)) { filter(i, j, k) = 0; }

                else if ((i == 1 && j == 0) || (i == 0 && j == 1)) { filter(i, j, k) = -1; }

                else if (i == 2 && j == 1) { filter(i, j, k) = 1; }

                else { filter(i, j, k) = 2; }


            }
        }
    }

    result.data = data.convolve(filter);
    result.data.clamp(0, 255);
    result.data.rescale(255);

    return result;
}

// PIETRO
DAISGram DAISGram::smooth(int h) {
    DAISGram result;
    Tensor filter(h, h, getDepth());
    float a = 1.0 / (h * h);

    for (int i = 0; i < filter.rows(); i++) {
        for (int j = 0; j < filter.cols(); j++) {
            for (int k = 0; k < filter.depth(); k++) {
                filter.operator()(i, j, k) = a;
            }
        }
    }

    result.data = data.convolve(filter);
    result.data.clamp(0, 255);

    // MV: Causes wrong results... Rounding?
    // result.data.rescale(255);

    return result;
}

// THOMAS
DAISGram DAISGram::edge() {
    DAISGram result;
    Tensor filter(3, 3, getDepth());

    // Creating filter
    for (int i = 0; i < filter.rows(); i++) {
        for (int j = 0; j < filter.cols(); j++) {
            for (int k = 0; k < filter.depth(); k++) {
                if (i == 1 and j == 1) {
                    filter(i, j, k) = 8;
                } else {
                    filter(i, j, k) = -1;
                }
            }
        }
    }

    // Applying grayscale to this and saving into result (this isn't modified)
    result = grayscale();

    // Convolving the image with the filter
    result.data = result.data.convolve(filter);

    // Clamping the result tensor
    result.data.clamp(0, 255);

    return result;
}

// MATTIA
DAISGram DAISGram::blend(const DAISGram &rhs, float alpha) {
    // Verifico se il tensore corrente e il tensore di rhs hanno le stesse dimensioni
    if (data.rows() != rhs.data.rows() || data.cols() != rhs.data.cols() || data.depth() != rhs.data.depth()) {
        throw dimension_mismatch();
    }

    // Check 0 <= alpha <= 1
    if (alpha - 1 > EPSILON ||  alpha - 0 < -EPSILON) {
        throw unknown_exception();
    }

    DAISGram ret;
    ret.data = data * alpha + rhs.data * (1 - alpha);

    return ret;
}

// MATTIA
DAISGram DAISGram::greenscreen(DAISGram &bkg, int rgb[], float threshold[]) {
    // Verifico se il tensore corrente e il tensore di bkg hanno le stesse dimensioni
    if (data.rows() != bkg.data.rows() || data.cols() != bkg.data.cols() || data.depth() != bkg.data.depth()) {
        throw dimension_mismatch();
    }

    // Creo il tensore di ritorno, copiandolo dal tensore corrente.
    Tensor r(data);

    for (int i = 0; i < r.rows(); i++) {
        for (int j = 0; j < r.cols(); j++) {
            bool replace{true};
            int k{0};
            // Verifico ogni canale del tensore. Uso replace per terminare anticipatamente il loop se necessario
            while (k < getDepth() && replace) {
                replace = ((r(i, j, k) >= (rgb[k] - threshold[k])) && (r(i, j, k) <= (rgb[k] + threshold[k])));
                k++;
            }

            // Se devo sostituire i valori
            if (replace) {
                // Sostituisco i valori per tutti i canali
                for (k = 0; k < r.depth(); k++) {
                    r(i, j, k) = bkg.data(i, j, k);
                }
            }
        }
    }

    DAISGram ret;
    ret.data = r;

    return ret;
}

// THOMAS
DAISGram DAISGram::equalize() {
    DAISGram result;
    result.data = Tensor(getRows(), getCols(), getDepth());

    for (int k = 0; k < getDepth(); k++) {
        int histogram[256] = {0};

        // Creating the histogram
        for (int i = 0; i < getRows(); i++) {
            for (int j = 0; j < getCols(); j++) {
                histogram[(int) data(i, j, k)]++;
            }
        }

        int cdf_min = 0;
        // Calculating cdf of each gray value and cdf_min as well
        for (int i = 0; i < 255; i++) {
            histogram[i+1] += histogram[i];
            if (cdf_min == 0 && histogram[i] != 0) {
                cdf_min = histogram[i];
            }
        }

        // Equalizing the image by applying the formula
        for (int i = 0; i < getRows(); i++) {
            for (int j = 0; j < getCols(); j++) {
                int cdf = histogram[(int)data(i, j, k)];

                result.data(i, j, k) = round(((float)(cdf - cdf_min) / (float)(getRows() * getCols() - cdf_min)) * 255);
            }
        }
    }

    return result;
}
