#pragma once
#include "Faust_Matrix.h"
#include <stdexcept>
#include <exception>


namespace FM {
		Matrix::Matrix(size_t r, size_t c) :
			rows(r),cols(c)
		{
			if (rows==0||cols==0) {
				throw std::invalid_argument("rows and cols must be greater than 0");
			}
			if (rows > matrix.max_size() / cols) {
				throw std::length_error(
					"Matrix dimensions are too large"
				);
			}
			matrix.resize(rows * cols);
		};
		explicit Matrix::operator double() const {
			if (rows == 1 && cols == 1) {
				return matrix[0];
			}
			else {
				throw std::runtime_error("Matrix is not 1x1");
			}
		};
		size_t Matrix::get_rows() const {
			return rows;
		};
		size_t Matrix::get_cols() const {
			return cols;
		};
		const double& Matrix::operator[](size_t idx) const {
			return matrix[idx];
		};
		double& Matrix::operator [](size_t idx) {
			return matrix[idx];
		};
		Matrix Matrix::operator-( )const {
			Matrix res = *this;
			size_t k = 0;
			for (size_t i = 0; i < rows; i++) {
				for (size_t j = 0; j < cols; j++) {
					k = i *cols + j;
					res[k] = -1 * matrix[k];
				}
			}
			return res;
		};
		Matrix& Matrix::operator*=(const Matrix& rhs) {
			if (rows != rhs.cols || cols != rhs.rows) {
				throw std::invalid_argument(
					"Incompatible matrix dimensions"
				);
			}
			Matrix res(rows, rhs.get_cols());
			double sum = 0.0;
			for (size_t i = 0; i < rows; i++) {
				for (size_t j = 0; j < rhs.get_cols(); j++) {
					sum = 0.0;
					for (size_t k = 0; k < cols; k++) {
						sum += matrix[i * cols + k] * rhs[k * rhs.get_cols() + j];
					}
					res[i * rhs.get_cols() + j] = sum;
				}
			}
			*this = res;
			return *this;
		};
		Matrix& Matrix::operator*=(double scalar) {

			Matrix res = *this;
			for(size_t i=0;i<res.get_rows();i++) {
				for(size_t j=0;j<res.get_cols();j++) {
					res[i * res.get_cols() + j] *= scalar;
				}
			}
			*this = res;
			return *this;
		};
		Matrix& Matrix::operator +=(const Matrix& rhs) {
			if (rows != rhs.rows || cols != rhs.cols) {
				throw std::invalid_argument(
					"Incompatible matrix dimensions"
				);
			}
			Matrix res = *this;
			size_t k = 0;
			for (size_t i = 0; i < res.get_rows(); i++) {
				for (size_t j = 0; j < res.get_cols(); j++) {
					k = i * res.get_cols() + j;
					res[k] += rhs[k];
				}
			}
			*this = res;
			return *this;
		};
		Matrix& Matrix::operator -=(const Matrix& rhs) {
			if (rows != rhs.rows || cols != rhs.cols) {
				throw std::invalid_argument(
					"Incompatible matrix dimensions"
				);
			}
			Matrix res = *this;
			size_t k = 0;
			for (size_t i = 0; i < res.get_rows(); i++) {
				for (size_t j = 0; j < res.get_cols(); j++) {
					k = i * res.get_cols() + j;
					res[k] -= rhs[k];
				}
			}
			*this = res;
			return *this;
		};
	Matrix operator+(const Matrix& mat1, const Matrix& mat2) {
		if (mat1.get_cols()!= mat2.get_cols()||mat1.get_rows()!=mat2.get_rows()) {
			throw std::runtime_error("Matrix sizes are not equal");
		} 
		Matrix res = mat1;
		return res += mat2;
		
	};
	Matrix operator-(const Matrix& mat1, const Matrix& mat2) {
		if (mat1.get_cols() != mat2.get_cols() || mat1.get_rows() != mat2.get_rows()) {
			throw std::runtime_error("Matrix sizes are not equal");
		}
		Matrix res = mat1;
		return res -= mat2;
	};
	Matrix operator*(const Matrix& mat1, const Matrix& mat2) {
		if (mat1.get_cols() != mat2.get_rows()) {
			throw std::runtime_error("Matrix sizes are not compatible for multiplication");
		}
		Matrix res = mat1;
		return res *= mat2;
	};

	Matrix operator*(const Matrix& mat, double scalar) {
		Matrix res = mat;
		return res *= scalar;
	};
	Matrix operator*(double scalar, const Matrix& mat) {
		Matrix res = mat;
		return res *= scalar;
	};

	std::ostream& operator<<(std::ostream& os, const Matrix& mat) {
		const size_t rows = mat.get_rows();
		const size_t cols = mat.get_cols();

		for (size_t i = 0; i < rows; ++i) {
			if (i != 0) os << '\n';

			for (size_t j = 0; j < cols; ++j) {
				if (j != 0) os << ' ';
				os << mat[i * cols + j];
			}
		}

		return os;
	}

	std::istream& operator>>(std::istream& is, Matrix& mat) {
		const size_t count = mat.get_rows() * mat.get_cols();

		for (size_t idx = 0; idx < count; ++idx) {
			double value;

			if (!(is >> value)) {
				return is;
			}

			mat[idx] = value;
		}

		return is;
	}
	Matrix transpose(const Matrix& mat) {
		Matrix res(mat.get_cols(), mat.get_rows());
		for (size_t i = 0; i < mat.get_rows(); i++) {
			for (size_t j = 0; j < mat.get_cols(); j++) {
				res[j * res.get_cols() + i] = mat[i * mat.get_cols() + j];
			}
		}
		return res;
	};
}
