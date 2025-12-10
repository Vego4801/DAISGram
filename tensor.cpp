#include <iostream>
#include <string>
#include <random>
#include <math.h>
#include <fstream>

#include "dais_exc.h"
#include "tensor.h"

#define PI 3.141592654
#define FLT_MAX 3.402823466e+38F /* max value */
#define FLT_MIN 1.175494351e-38F /* min positive value */

using namespace std;


/**
 * Random Initialization
 * 
 * Perform a random initialization of the tensor
 * 
 * @param mean The mean
 * @param std  Standard deviation
 */
void Tensor::init_random(float mean, float std) {
    if (data) {

        std::default_random_engine generator;
        std::normal_distribution<float> distribution(mean, std);

        for (int i = 0; i < r; i++) {
            for (int j = 0; j < c; j++) {
                for (int k = 0; k < d; k++) {
                    this->operator()(i, j, k) = distribution(generator);
                }
            }
        }

    } else {
        throw (tensor_not_initialized());
    }
}

Tensor::Tensor() {
    r = 0;
    c = 0;
    d = 0;
    data = nullptr;
}

Tensor::Tensor(int r, int c, int d, float v) {
    data = nullptr;
    this->init(r, c, d, v);
}

Tensor::~Tensor() {
    // Dealloco l'array data
    delete[] data;
}

float Tensor::operator()(int i, int j, int k) const {
    if (!data) {
        throw tensor_not_initialized(); // Verifico se tensore inizializzato
    } else {
        if (!((i >= 0 && i < rows()) && (j >= 0 && j < cols()) && (k >= 0 && k < depth()))) {
            throw index_out_of_bound(); // Verifico se sono interno ai limiti del tensore
        } else {
            return data[(k * rows() * cols()) + (j * rows()) + i];
        }
    }
}

float &Tensor::operator()(int i, int j, int k) {
    if (!data) {
        throw tensor_not_initialized(); // Verifico se tensore inizializzato
    } else {
        if (!((i >= 0 && i < rows()) && (j >= 0 && j < cols()) && (k >= 0 && k < depth()))) {
            throw index_out_of_bound(); // Verifico se sono interno ai limiti del tensore
        } else {
            return data[(k * rows() * cols()) + (j * rows()) + i];
        }
    }
}

// MATTIA
Tensor::Tensor(const Tensor &that) {
    // Costruttore per copia
    data = nullptr;
    this->init(that.rows(), that.cols(), that.depth());

    for (int i = 0; i < rows(); i++) {
        for (int j = 0; j < cols(); j++) {
            for (int k = 0; k < depth(); k++) {
                operator()(i, j, k) = that(i, j, k);
            }
        }
    }
}

// Metodo ausiliario per le operazioni matematiche
Tensor math_operation(const Tensor &lhs, const Tensor &rhs, char op) {
    // Verifico che lhs e rhs abbiano le stesse dimensioni
    if (lhs.rows() != rhs.rows() || lhs.cols() != rhs.cols() || lhs.depth() != rhs.depth()) {
        throw dimension_mismatch();
    }

    Tensor res(lhs.rows(), lhs.cols(), lhs.depth());

    for (int i = 0; i < res.rows(); i++) {
        for (int j = 0; j < res.cols(); j++) {
            for (int k = 0; k < res.depth(); k++) {
                if (op == '+') {
                    res(i, j, k) = lhs(i, j, k) + rhs(i, j, k);
                } else if (op == '-') {
                    res(i, j, k) = lhs(i, j, k) - rhs(i, j, k);
                } else if (op == '/') {
                    if (abs(rhs(i, j, k) - 0) < EPSILON) { // Se divisone per 0 lancio eccezione
                        throw unknown_exception();
                    } else {
                        res(i, j, k) = lhs(i, j, k) / rhs(i, j, k);
                    }
                } else if (op == '*') {
                    res(i, j, k) = lhs(i, j, k) * rhs(i, j, k);
                } else {
                    throw unknown_operation();
                }
            }
        }
    }
    return res;
}

Tensor math_operation(const Tensor &lhs, const float &rhs, char op) {
    Tensor tmp(lhs.rows(), lhs.cols(), lhs.depth(), rhs);
    return math_operation(lhs, tmp, op);
}

// PIETRO
Tensor Tensor::operator-(const Tensor &rhs) const {
    if (!data || !rhs.data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '-');
}

// PIETRO

Tensor Tensor::operator+(const Tensor &rhs) const {
    if (!data || !rhs.data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '+');
}

// PIETRO
Tensor Tensor::operator*(const Tensor &rhs) const {
    if (!data || !rhs.data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '*');
}

// PIETRO
Tensor Tensor::operator/(const Tensor &rhs) const {
    if (!data || !rhs.data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '/');
}

// PIETRO
Tensor Tensor::operator-(const float &rhs) const {
    if (!data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '-');
}

// PIETRO
Tensor Tensor::operator+(const float &rhs) const {
    if (!data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '+');
}

// PIETRO
Tensor Tensor::operator*(const float &rhs) const {
    if (!data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '*');
}

// PIETRO
Tensor Tensor::operator/(const float &rhs) const {
    if (!data) throw tensor_not_initialized();

    return math_operation(*this, rhs, '/');
}

// PIETRO
Tensor &Tensor::operator=(const Tensor &other) {
    if (this != &other) { // Verifico che non si tratti di assegnamento allo stesso tensore (es. a = a)
        // Works well with an empty other as well
        this->init(other.rows(), other.cols(), other.depth());

        for (int i = 0; i < rows(); i++) {
            for (int j = 0; j < cols(); j++) {
                for (int k = 0; k < depth(); k++) {
                    operator()(i, j, k) = other(i, j, k);
                }
            }
        }
    }

    return *this;
}

// THOMAS
bool Tensor::operator==(const Tensor &rhs) const {
    if (!data || !rhs.data) {
        throw tensor_not_initialized();
    }

    if (rows() != rhs.rows() || cols() != rhs.cols() || depth() != rhs.depth()) {
        throw dimension_mismatch();
    }

    bool equal{true}; // variabile di supporto per uscita andicipata dai 3 loop
    int i{0}, j{0}, k{0};

    while (i < rows() && equal) {
        j = 0;
        while (j < cols() && equal) {
            k = 0;
            while (k < depth() && equal) {
                equal = abs(this->operator()(i, j, k) - rhs(i, j, k)) < EPSILON;
                k++;
            }
            j++;
        }
        i++;
    }

    return equal;
}

// THOMAS
void Tensor::init(int r, int c, int d, float v) {
    // Throw an exception in case at least one value of the new dimension is negative or zero
    if (r <= 0 or c <= 0 or d <= 0) {
        throw index_out_of_bound();
    }

    if (!data) {
        data = new float[r * c * d]; // Matrice linearizzata
    } else {
        if (rows() * cols() * depth() != r * c * d) {// Evito di deallocare l'array se la lunghezza del nuovo array è la stessa
            delete[] data;
            data = new float[r * c * d];
        }
    }

    this->r = r;
    this->c = c;
    this->d = d;

    // Initialization
    for (int i = 0; i < rows(); i++) {
        for (int j = 0; j < cols(); j++) {
            for (int k = 0; k < depth(); k++) {
                this->operator()(i, j, k) = v;
            }
        }
    }
}

// THOMAS
void Tensor::clamp(float low, float high) {
    if (!data) {
        throw tensor_not_initialized();
    } else {
        for (int i = 0; i < r; i++) {
            for (int j = 0; j < c; j++) {
                for (int k = 0; k < d; k++) {

                    // Setting High those values that are higher than the threshold
                    if (this->operator()(i, j, k) > high) {
                        this->operator()(i, j, k) = high;

                        // Same for lower values
                    } else if (this->operator()(i, j, k) < low) {
                        this->operator()(i, j, k) = low;
                    }
                }
            }
        }
    }
}

// MATTIA
void Tensor::rescale(float new_max) {
    if (!data) {
        throw tensor_not_initialized();
    }

    for (int k = 0; k < depth(); k++) {
        float min = getMin(k);
        float max = getMax(k);

        for (int i = 0; i < rows(); i++) {
            for (int j = 0; j < cols(); j++) {
                this->operator()(i, j, k) = ((this->operator()(i, j, k) - min) / (max - min)) * new_max;
            }
        }
    }
}

// PIETRO
Tensor Tensor::padding(int pad_h, int pad_w) const {
    if (!data) {
        throw tensor_not_initialized();
    }

    Tensor result((rows() + 2 * pad_h), (cols() + 2 * pad_w), depth());

    for (int i = 0; i < result.rows(); i++) {
        for (int j = 0; j < result.cols(); j++) {
            for (int k = 0; k < result.depth(); k++) {
                //caso in cui sono nel bordo(padding)
                if ((i >= 0 && i < pad_h) ||
                    (j >= 0 && j < pad_w) ||
                    (j < result.cols() && j >= (result.cols() - pad_w)) ||
                    (i < result.rows() && i >= (result.rows() - pad_h)))
                    result(i, j, k) = 0;
                    //caso in cui sono nell'immagine
                else result(i, j, k) = operator()(i - pad_h, j - pad_w, k);
            }
        }
    }

    return result;
}

// THOMAS
Tensor Tensor::subset(unsigned int row_start, unsigned int row_end, unsigned int col_start, unsigned int col_end,
                      unsigned int depth_start, unsigned int depth_end) const {
    if (!data) {
        throw tensor_not_initialized();
    }
    if (!(  row_start >= 0 && row_start < (unsigned int) rows() &&
            row_end >= 0 && row_end < (unsigned int) rows() &&
            col_start >= 0 && col_start < (unsigned int) cols() &&
            col_end >= 0 && col_end < (unsigned int) cols() &&
            depth_start >= 0 && depth_start < (unsigned int) depth() &&
            depth_end >= 0 && depth_end < (unsigned int) depth() &&
            row_start < row_end &&
            col_start < col_end &&
            depth_start < depth_end)) {
        throw index_out_of_bound();
    }

    // Initialization of the new tensor with given ranges
    Tensor t(row_end - row_start, col_end - col_start, depth_end - depth_start);

    // Copy the subset of this.data into t.data
    for (unsigned int i = row_start; i < row_end; i++) {
        for (unsigned int j = col_start; j < col_end; j++) {
            for (unsigned int k = depth_start; k < depth_end; k++) {
                t(i - row_start, j - col_start, k - depth_start) = this->operator()(i, j, k);
            }
        }
    }

    return t;
}

// MATTIA
Tensor Tensor::concat(const Tensor &rhs, int axis) const {
    if (!data || !rhs.data) {
        throw tensor_not_initialized();
    }

    if (axis < 0 || axis > 2) {
        throw unknown_exception();
    }

    int new_r = rows();
    int new_c = cols();
    int new_d = depth();

    if (axis == 0) { // Rows
        if (cols() != rhs.cols() || depth() != rhs.depth()) {
            throw concat_wrong_dimension();
        } else {
            new_r += rhs.rows();
        }
    } else if (axis == 1) { // Cols
        if (rows() != rhs.rows() || depth() != rhs.depth()) {
            throw concat_wrong_dimension();
        } else {
            new_c += rhs.cols();
        }
    } else if (axis == 2) { // Depth
        if (rows() != rhs.rows() || cols() != rhs.cols()) {
            throw concat_wrong_dimension();
        } else {
            new_d += rhs.depth();
        }
    }

    Tensor ret{new_r, new_c, new_d};

    for (int i = 0; i < ret.rows(); i++) {
        for (int j = 0; j < ret.cols(); j++) {
            for (int k = 0; k < ret.depth(); k++) {
                float dato{0};
                if (axis == 0 && i >= rows()) {
                    dato = rhs(i - rows(), j, k);
                } else if (axis == 1 && j >= cols()) {
                    dato = rhs(i, j - cols(), k);
                } else if (axis == 2 && k >= depth()) {
                    dato = rhs(i, j, k - depth());
                } else {
                    dato = this->operator()(i, j, k);
                }
                ret(i, j, k) = dato;
            }
        }
    }
    return ret;
}

// PIETRO
Tensor Tensor::convolve(const Tensor &f) const {
    if (!data || !f.data) {
        throw tensor_not_initialized();
    }

    if (f.rows() != f.cols() || depth() != f.depth()) {
        throw dimension_mismatch();
    }

    if (f.rows() % 2 != 1) {
        throw filter_odd_dimensions();
    }

    int p_rows = (f.rows() - 1) / 2;
    int p_cols = (f.cols() - 1) / 2;
    Tensor padded = padding(p_rows, p_rows);
    Tensor result(rows(), cols(), depth());

    for (int k = 0; k < result.depth(); k++) {
        for (int j = 0; j < result.cols(); j++) {
            for (int i = 0; i < result.rows(); i++) {
                float sum{0};
                for (int x = -p_rows; x <= p_rows; x++) {
                    for (int y = -p_cols; y <= p_cols; y++) {
                        sum += padded(i + p_rows + x, j + p_cols + y, k) * f(x + p_rows, y + p_cols, k);
                    }
                }
                result(i, j, k) = sum;
            }
        }
    }

    return result;
}

int Tensor::rows() const {
    return r;
}

int Tensor::cols() const {
    return c;
}

int Tensor::depth() const {
    return d;
}

// THOMAS
float Tensor::getMin(int k) const {
    float min = FLT_MAX;

    if (data == nullptr) {
        throw tensor_not_initialized();
    } else if (k < 0 || k >= depth()) {
        throw index_out_of_bound();
    } else {
        for (int i = 0; i < rows(); i++) {
            for (int j = 0; j < cols(); j++) {
                min = (this->operator()(i, j, k) < min) ? this->operator()(i, j, k) : min;
            }
        }
    }

    return min;
}

// THOMAS
float Tensor::getMax(int k) const {
    float max = FLT_MIN;

    if (data == nullptr) {
        throw tensor_not_initialized();
    } else if (k < 0 || k >= depth()) {
        throw index_out_of_bound();
    } else {
        for (int i = 0; i < rows(); i++) {
            for (int j = 0; j < cols(); j++) {
                max = (this->operator()(i, j, k) > max) ? this->operator()(i, j, k) : max;
            }
        }
    }

    return max;
}

void Tensor::showSize() const {
    std::cout << rows() << " x " << cols() << " x " << depth() << std::endl;
}

// THOMAS
ostream &operator<<(ostream &stream, const Tensor &obj) {
    /*	esempio del risultato
        { [1,2,3], [4,5,6], [7,8,9] }
        { [1,2,3], [4,5,6], [7,8,9] }
        { [1,2,3], [4,5,6], [7,8,9] }
    */

    for (int i = 0; i < obj.rows(); i++) {
        stream << "{ ";
        for (int j = 0; j < obj.cols(); j++) {
            stream << "[";
            for (int k = 0; k < obj.depth(); k++) {
                stream << obj(i, j, k) << ((k + 1 != obj.d) ? "," : "");
            }
            stream << "]" << ((j + 1 != obj.c) ? ", " : "");
        }
        stream << " }" << endl;
    }

    return stream;
}

// MATTIA
void Tensor::read_file(string filename) {
    ifstream f{filename};
    if (!f) {
        throw unable_to_read_file();
    }

    int r{0}, c{0}, d{0};

    string line;
    getline(f, line);
    r = stoi(line); // Rows
    getline(f, line);
    c = stoi(line); // Cols
    getline(f, line);
    d = stoi(line); // Depth

    this->init(r, c, d);

    for (int k = 0; k < depth(); k++) {
        for (int i = 0; i < rows(); i++) {
            for (int j = 0; j < cols(); j++) {
                getline(f, line); // Leggo valore
                this->operator()(i, j, k) = stof(line); // Converto da stringa a float
            }
        }
    }

    f.close(); // Chiudo lo stream
}

// MATTIA
void Tensor::write_file(string filename) {
    if (!data) { // Verifico se il tensore è inizizalizzato
        throw tensor_not_initialized();
    }

    ofstream of(filename, ios::out);  // Creo lo stream per la scrittura
    if (!of) {
        throw unable_to_read_file();
    }

    of << rows() << endl;
    of << cols() << endl;
    of << depth() << endl;

    for (int k = 0; k < depth(); k++) {
        for (int i = 0; i < rows(); i++) {
            for (int j = 0; j < cols(); j++) {
                of << this->operator()(i, j, k) << endl;
            }
        }
    }

    of.close(); // Chiudo lo stream
}
