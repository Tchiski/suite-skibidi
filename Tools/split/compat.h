// Lets demucs.cpp build with any Eigen 3.3.9x / 3.4
#include <memory>
#include <Eigen/Dense>
#if ! (EIGEN_WORLD_VERSION >= 3 && EIGEN_MAJOR_VERSION >= 4)
namespace Eigen { template <typename T, int N> using Vector = Matrix<T, N, 1>; template <typename T, int N> using RowVector = Matrix<T, 1, N>; }
#endif
