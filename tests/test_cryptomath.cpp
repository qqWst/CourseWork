#include "cryptomath.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <string>

using namespace std;

namespace {

void require(bool condition, const string &message)
{
    if (!condition) {
        cerr << "Проверка не пройдена: " << message << '\n';
        exit(EXIT_FAILURE);
    }
}

void check(const CryptoMath::Input &input, int64_t expected)
{
    CryptoMath::Solution solution;
    string error;
    require(CryptoMath::solve(input, solution, error), "solve(): " + error);
    require(error.empty(), "успешное вычисление не должно возвращать ошибку");
    require(solution.answer == expected, "неверный эталонный ответ");
    require(!solution.steps.empty(), "для решения сформированы шаги");
}

void reject(const CryptoMath::Input &input)
{
    CryptoMath::Solution solution;
    string error;
    require(!CryptoMath::solve(input, solution, error), "некорректный ввод отклонён");
    require(!error.empty(), "для неверного ввода сформировано объяснение ошибки");
}

}

int main()
{
    using CryptoMath::Algorithm;
    using CryptoMath::Input;

    check({Algorithm::Euclid, 252, 105, 0}, 21);
    check({Algorithm::Euclid, 0, 42, 0}, 42);
    check({Algorithm::ModularInverse, 17, 0, 3120}, 2753);
    check({Algorithm::ModularPower, 4, 13, 497}, 445);
    check({Algorithm::ModularPower, 37, 0, 101}, 1);
    check({Algorithm::EulerTotient, 0, 0, 36}, 12);

    check({Algorithm::ModularPower, 999'999'999, 2, 1'000'000'000}, 1);

    reject({Algorithm::Euclid, 0, 0, 0});
    reject({Algorithm::ModularInverse, 6, 0, 15});
    reject({Algorithm::ModularPower, 5, -1, 7});
    reject({Algorithm::EulerTotient, 0, 0, 1});
    reject({Algorithm::EulerTotient, 0, 0, 1'000'000'001});

    Algorithm parsed = Algorithm::Euclid;
    require(CryptoMath::algorithmFromKey("euler_phi", parsed), "ключ алгоритма распознан");
    require(parsed == Algorithm::EulerTotient, "ключ соответствует функции Эйлера");
    require(!CryptoMath::algorithmFromKey("unknown", parsed), "неизвестный ключ отклонён");

    mt19937 generator(20261214u);
    for (int i = 0; i < 500; ++i) {
        const int64_t a = static_cast<int64_t>(generator() % 1'000'000u);
        const int64_t b = static_cast<int64_t>(generator() % 1'000'000u);
        if (a != 0 || b != 0) {
            check({Algorithm::Euclid, a, b, 0}, gcd(a, b));
        }

        const int64_t modulus = 2 + static_cast<int64_t>(generator() % 997u);
        const uint32_t baseRange = static_cast<uint32_t>(modulus - 1);
        const int64_t base = 1 + static_cast<int64_t>(generator() % baseRange);
        const int64_t exponent = static_cast<int64_t>(generator() % 30u);
        int64_t referencePower = 1 % modulus;
        for (int64_t power = 0; power < exponent; ++power) {
            referencePower = (referencePower * base) % modulus;
        }
        check({Algorithm::ModularPower, base, exponent, modulus}, referencePower);
    }

    for (int64_t n = 2; n <= 300; ++n) {
        int64_t expectedPhi = 0;
        for (int64_t value = 1; value <= n; ++value) {
            if (gcd(value, n) == 1) {
                ++expectedPhi;
            }
        }
        check({Algorithm::EulerTotient, 0, 0, n}, expectedPhi);

        for (int64_t a = 1; a < n; ++a) {
            if (gcd(a, n) == 1) {
                CryptoMath::Solution inverse;
                string error;
                require(CryptoMath::solve({Algorithm::ModularInverse, a, 0, n}, inverse, error),
                        "обратный элемент найден для взаимно простых чисел");
                require((a * inverse.answer) % n == 1, "обратный элемент удовлетворяет сравнению");
            }
        }
    }

    cout << "Все проверки математического ядра пройдены.\n";
    return EXIT_SUCCESS;
}
