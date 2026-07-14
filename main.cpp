#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct FunctionDefinition {
    std::function<double(double)> evaluate;
    std::string description;
};

struct RootResult {
    double root = 0.0;
    double functionValue = 0.0;
    double finalError = 0.0;
    int iterations = 0;
    bool converged = false;
    std::string reason;
};

constexpr double ZERO_EPSILON = 1e-14;
constexpr double VALUE_LIMIT = 1e100;

std::string trim(std::string text) {
    auto notSpace = [](unsigned char ch) {
        return !std::isspace(ch);
    };

    text.erase(text.begin(), std::find_if(text.begin(), text.end(), notSpace));
    text.erase(std::find_if(text.rbegin(), text.rend(), notSpace).base(), text.end());
    return text;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

double readDouble(const std::string& prompt) {
    while (true) {
        std::string line = trim(readLine(prompt));
        std::replace(line.begin(), line.end(), ',', '.');

        std::stringstream parser(line);
        double value;
        char remaining;

        if ((parser >> value) && !(parser >> remaining)) {
            return value;
        }

        std::cout << "Input tidak valid. Contoh input: 1.5 atau 0.000001\n";
    }
}

int readInt(const std::string& prompt, int minimum, int maximum) {
    while (true) {
        std::string line = trim(readLine(prompt));
        std::stringstream parser(line);
        int value;
        char remaining;

        if ((parser >> value) && !(parser >> remaining) &&
            value >= minimum && value <= maximum) {
            return value;
        }

        std::cout << "Masukkan bilangan bulat antara "
                  << minimum << " dan " << maximum << ".\n";
    }
}

bool readYesNo(const std::string& prompt) {
    while (true) {
        std::string answer = trim(readLine(prompt));
        std::transform(answer.begin(), answer.end(), answer.begin(),
            [](unsigned char ch) {
                return static_cast<char>(std::tolower(ch));
            });

        if (answer == "y" || answer == "ya") {
            return true;
        }
        if (answer == "n" || answer == "tidak") {
            return false;
        }

        std::cout << "Masukkan y atau n.\n";
    }
}

std::string formatNumber(double value) {
    if (std::abs(value) < ZERO_EPSILON) {
        value = 0.0;
    }

    std::ostringstream out;
    out << std::fixed << std::setprecision(8) << value;
    std::string text = out.str();

    while (!text.empty() && text.back() == '0') {
        text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
        text.pop_back();
    }
    if (text == "-0") {
        text = "0";
    }

    return text;
}

double evaluatePolynomial(const std::vector<double>& coefficients, double x) {
    // Skema Horner
    double result = 0.0;
    for (double coefficient : coefficients) {
        result = result * x + coefficient;
    }
    return result;
}

std::string polynomialToString(const std::vector<double>& coefficients) {
    const int degree = static_cast<int>(coefficients.size()) - 1;
    std::ostringstream expression;
    bool hasTerm = false;

    for (std::size_t i = 0; i < coefficients.size(); ++i) {
        double coefficient = coefficients[i];
        int power = degree - static_cast<int>(i);

        if (std::abs(coefficient) < ZERO_EPSILON) {
            continue;
        }

        bool negative = coefficient < 0.0;
        double absoluteCoefficient = std::abs(coefficient);

        if (!hasTerm) {
            if (negative) {
                expression << "-";
            }
        } else {
            expression << (negative ? " - " : " + ");
        }

        bool omitCoefficient =
            std::abs(absoluteCoefficient - 1.0) < ZERO_EPSILON && power > 0;

        if (!omitCoefficient) {
            expression << formatNumber(absoluteCoefficient);
            if (power > 0) {
                expression << "*";
            }
        }

        if (power > 0) {
            expression << "x";
            if (power > 1) {
                expression << "^" << power;
            }
        }

        hasTerm = true;
    }

    return hasTerm ? expression.str() : "0";
}

std::vector<double> inputPolynomialCoefficients(const std::string& label) {
    std::cout << "\nInput " << label << "\n";

    int degree = readInt("Derajat polinomial (0-20): ", 0, 20);
    std::vector<double> coefficients(static_cast<std::size_t>(degree + 1));

    std::cout << "Masukkan koefisien dari pangkat tertinggi sampai konstanta.\n";

    for (int power = degree; power >= 0; --power) {
        int index = degree - power;
        coefficients[static_cast<std::size_t>(index)] =
            readDouble("Koefisien x^" + std::to_string(power) + " = ");
    }

    return coefficients;
}

FunctionDefinition inputFunction() {
    std::cout << "\nPILIH JENIS FUNGSI\n";
    std::cout << "1. Polinomial\n";
    std::cout << "2. Pecahan rasional\n";
    std::cout << "3. Trigonometri dan linear\n";

    int choice = readInt("Pilihan: ", 1, 3);

    if (choice == 1) {
        std::vector<double> coefficients =
            inputPolynomialCoefficients("fungsi polinomial");

        return FunctionDefinition{
            [coefficients](double x) {
                return evaluatePolynomial(coefficients, x);
            },
            "f(x) = " + polynomialToString(coefficients)
        };
    }

    if (choice == 2) {
        std::vector<double> numerator =
            inputPolynomialCoefficients("pembilang");
        std::vector<double> denominator =
            inputPolynomialCoefficients("penyebut");

        bool zeroDenominator = true;
        for (double coefficient : denominator) {
            if (std::abs(coefficient) >= ZERO_EPSILON) {
                zeroDenominator = false;
                break;
            }
        }

        if (zeroDenominator) {
            throw std::invalid_argument(
                "Penyebut tidak boleh berupa polinomial nol."
            );
        }

        return FunctionDefinition{
            [numerator, denominator](double x) {
                double denominatorValue =
                    evaluatePolynomial(denominator, x);

                if (std::abs(denominatorValue) < ZERO_EPSILON) {
                    throw std::domain_error(
                        "Fungsi tidak terdefinisi karena penyebut mendekati nol."
                    );
                }

                return evaluatePolynomial(numerator, x) / denominatorValue;
            },
            "f(x) = (" + polynomialToString(numerator) + ") / (" +
            polynomialToString(denominator) + ")"
        };
    }

    std::cout << "\nBentuk fungsi:\n";
    std::cout << "f(x) = a*sin(b*x + c) + d*cos(e*x + f) + g*x + h\n";
    std::cout << "Sudut menggunakan radian.\n";
    std::cout << "Contoh cos(x)-x: a=0, d=1, e=1, f=0, g=-1, h=0.\n\n";

    double a = readDouble("a = ");
    double b = readDouble("b = ");
    double c = readDouble("c = ");
    double d = readDouble("d = ");
    double e = readDouble("e = ");
    double f = readDouble("f = ");
    double g = readDouble("g = ");
    double h = readDouble("h = ");

    return FunctionDefinition{
        [a, b, c, d, e, f, g, h](double x) {
            return a * std::sin(b * x + c)
                 + d * std::cos(e * x + f)
                 + g * x + h;
        },
        "f(x) = " + formatNumber(a) + "*sin(" +
        formatNumber(b) + "*x + " + formatNumber(c) + ") + " +
        formatNumber(d) + "*cos(" + formatNumber(e) + "*x + " +
        formatNumber(f) + ") + " + formatNumber(g) + "*x + " +
        formatNumber(h)
    };
}

bool safeEvaluate(
    const FunctionDefinition& function,
    double x,
    double& value,
    std::string& errorMessage
) {
    try {
        value = function.evaluate(x);
    } catch (const std::exception& error) {
        errorMessage = error.what();
        return false;
    }

    if (!std::isfinite(value)) {
        errorMessage = "Nilai fungsi bukan bilangan hingga.";
        return false;
    }

    if (std::abs(value) > VALUE_LIMIT) {
        errorMessage = "Nilai fungsi terlalu besar.";
        return false;
    }

    return true;
}

bool sameSign(double first, double second) {
    return (first > 0.0 && second > 0.0) ||
           (first < 0.0 && second < 0.0);
}

void printSeparator(int length) {
    std::cout << std::string(static_cast<std::size_t>(length), '-') << "\n";
}

RootResult bisection(
    const FunctionDefinition& function,
    double lowerBound,
    double upperBound,
    double tolerance,
    int maximumIterations
) {
    RootResult result;

    if (tolerance <= 0.0) {
        result.reason = "Toleransi harus lebih besar dari nol.";
        return result;
    }

    if (lowerBound == upperBound) {
        result.reason = "Batas bawah dan batas atas tidak boleh sama.";
        return result;
    }

    if (lowerBound > upperBound) {
        std::swap(lowerBound, upperBound);
    }

    double fLower = 0.0;
    double fUpper = 0.0;
    std::string errorMessage;

    if (!safeEvaluate(function, lowerBound, fLower, errorMessage)) {
        result.reason = "Gagal menghitung f(a): " + errorMessage;
        return result;
    }

    if (!safeEvaluate(function, upperBound, fUpper, errorMessage)) {
        result.reason = "Gagal menghitung f(b): " + errorMessage;
        return result;
    }

    if (std::abs(fLower) <= tolerance) {
        result.root = lowerBound;
        result.functionValue = fLower;
        result.converged = true;
        result.reason = "Batas bawah sudah memenuhi toleransi.";
        return result;
    }

    if (std::abs(fUpper) <= tolerance) {
        result.root = upperBound;
        result.functionValue = fUpper;
        result.converged = true;
        result.reason = "Batas atas sudah memenuhi toleransi.";
        return result;
    }

    if (sameSign(fLower, fUpper)) {
        result.reason =
            "Interval tidak mengurung akar karena f(a) dan f(b) bertanda sama.";
        return result;
    }

    std::cout << "\nTABEL ITERASI METODE BISECTION\n";
    printSeparator(119);
    std::cout << std::left
              << std::setw(6)  << "Iter"
              << std::setw(15) << "a"
              << std::setw(15) << "b"
              << std::setw(15) << "c"
              << std::setw(17) << "f(a)"
              << std::setw(17) << "f(b)"
              << std::setw(17) << "f(c)"
              << std::setw(15) << "Galat"
              << "\n";
    printSeparator(119);

    for (int iteration = 1; iteration <= maximumIterations; ++iteration) {
        double midpoint = lowerBound + (upperBound - lowerBound) / 2.0;
        double errorBound = std::abs(upperBound - lowerBound) / 2.0;
        double fMidpoint = 0.0;

        if (!safeEvaluate(function, midpoint, fMidpoint, errorMessage)) {
            result.root = midpoint;
            result.finalError = errorBound;
            result.iterations = iteration - 1;
            result.reason = "Gagal menghitung f(c): " + errorMessage;
            return result;
        }

        std::cout << std::left
                  << std::setw(6)  << iteration
                  << std::setw(15) << std::setprecision(8) << std::fixed << lowerBound
                  << std::setw(15) << upperBound
                  << std::setw(15) << midpoint
                  << std::setw(17) << std::setprecision(8) << std::scientific << fLower
                  << std::setw(17) << fUpper
                  << std::setw(17) << fMidpoint
                  << std::setw(15) << errorBound
                  << std::fixed << "\n";

        result.root = midpoint;
        result.functionValue = fMidpoint;
        result.finalError = errorBound;
        result.iterations = iteration;

        if (std::abs(fMidpoint) <= tolerance) {
            result.converged = true;
            result.reason = "|f(c)| sudah memenuhi toleransi.";
            break;
        }

        if (errorBound <= tolerance) {
            result.converged = true;
            result.reason = "Batas galat interval sudah memenuhi toleransi.";
            break;
        }

        if (sameSign(fLower, fMidpoint)) {
            lowerBound = midpoint;
            fLower = fMidpoint;
        } else {
            upperBound = midpoint;
            fUpper = fMidpoint;
        }
    }

    printSeparator(119);

    if (!result.converged) {
        result.reason = "Belum konvergen sampai maksimum iterasi.";
    }

    return result;
}

RootResult secant(
    const FunctionDefinition& function,
    double x0,
    double x1,
    double tolerance,
    int maximumIterations
) {
    RootResult result;

    if (tolerance <= 0.0) {
        result.reason = "Toleransi harus lebih besar dari nol.";
        return result;
    }

    if (x0 == x1) {
        result.reason = "Tebakan x0 dan x1 tidak boleh sama.";
        return result;
    }

    double f0 = 0.0;
    double f1 = 0.0;
    std::string errorMessage;

    if (!safeEvaluate(function, x0, f0, errorMessage)) {
        result.reason = "Gagal menghitung f(x0): " + errorMessage;
        return result;
    }

    if (!safeEvaluate(function, x1, f1, errorMessage)) {
        result.reason = "Gagal menghitung f(x1): " + errorMessage;
        return result;
    }

    std::cout << "\nTABEL ITERASI METODE SECANT\n";
    printSeparator(121);
    std::cout << std::left
              << std::setw(6)  << "Iter"
              << std::setw(15) << "x0"
              << std::setw(15) << "x1"
              << std::setw(15) << "x2"
              << std::setw(18) << "f(x0)"
              << std::setw(18) << "f(x1)"
              << std::setw(18) << "f(x2)"
              << std::setw(16) << "Galat"
              << "\n";
    printSeparator(121);

    for (int iteration = 1; iteration <= maximumIterations; ++iteration) {
        double denominator = f1 - f0;

        if (std::abs(denominator) < ZERO_EPSILON) {
            result.root = x1;
            result.functionValue = f1;
            result.iterations = iteration - 1;
            result.reason = "Penyebut rumus Secant terlalu kecil.";
            return result;
        }

        double x2 = x1 - f1 * (x1 - x0) / denominator;
        double f2 = 0.0;

        if (!std::isfinite(x2) || std::abs(x2) > VALUE_LIMIT) {
            result.root = x1;
            result.functionValue = f1;
            result.iterations = iteration - 1;
            result.reason = "Nilai pendekatan tidak stabil.";
            return result;
        }

        if (!safeEvaluate(function, x2, f2, errorMessage)) {
            result.root = x2;
            result.iterations = iteration - 1;
            result.reason = "Gagal menghitung f(x2): " + errorMessage;
            return result;
        }

        double error = std::abs(x2 - x1);

        std::cout << std::left
                  << std::setw(6)  << iteration
                  << std::setw(15) << std::setprecision(8) << std::fixed << x0
                  << std::setw(15) << x1
                  << std::setw(15) << x2
                  << std::setw(18) << std::setprecision(8) << std::scientific << f0
                  << std::setw(18) << f1
                  << std::setw(18) << f2
                  << std::setw(16) << error
                  << std::fixed << "\n";

        result.root = x2;
        result.functionValue = f2;
        result.finalError = error;
        result.iterations = iteration;

        if (std::abs(f2) <= tolerance) {
            result.converged = true;
            result.reason = "|f(x2)| sudah memenuhi toleransi.";
            break;
        }

        if (error <= tolerance) {
            result.converged = true;
            result.reason = "Perubahan nilai x sudah memenuhi toleransi.";
            break;
        }

        x0 = x1;
        f0 = f1;
        x1 = x2;
        f1 = f2;
    }

    printSeparator(121);

    if (!result.converged) {
        result.reason = "Belum konvergen sampai maksimum iterasi.";
    }

    return result;
}

void printResultSummary(
    const std::string& methodName,
    const RootResult& result
) {
    std::cout << "\nHASIL " << methodName << "\n";
    printSeparator(58);
    std::cout << "Status          : "
              << (result.converged ? "KONVERGEN" : "TIDAK KONVERGEN")
              << "\n";
    std::cout << std::setprecision(12) << std::fixed;
    std::cout << "Akar pendekatan : " << result.root << "\n";
    std::cout << "f(akar)         : " << result.functionValue << "\n";
    std::cout << "Galat akhir     : " << result.finalError << "\n";
    std::cout << "Jumlah iterasi  : " << result.iterations << "\n";
    std::cout << "Keterangan      : " << result.reason << "\n";
    printSeparator(58);
}

void printComparison(
    const RootResult& bisectionResult,
    const RootResult& secantResult
) {
    std::cout << "\nPERBANDINGAN HASIL\n";
    printSeparator(82);

    std::cout << std::left
              << std::setw(18) << "Metode"
              << std::setw(20) << "Status"
              << std::setw(22) << "Akar"
              << std::setw(12) << "Iterasi"
              << std::setw(10) << "Galat"
              << "\n";

    printSeparator(82);

    auto printRow = [](const std::string& method, const RootResult& result) {
        std::cout << std::left
                  << std::setw(18) << method
                  << std::setw(20)
                  << (result.converged ? "Konvergen" : "Tidak konvergen")
                  << std::setw(22) << std::setprecision(10) << std::fixed
                  << result.root
                  << std::setw(12) << result.iterations
                  << std::setw(10) << std::scientific
                  << result.finalError
                  << std::fixed << "\n";
    };

    printRow("Bisection", bisectionResult);
    printRow("Secant", secantResult);
    printSeparator(82);
}

void runProgram() {
    std::cout << "\n";
    std::cout << std::string(72, '=') << "\n";
    std::cout << " PROGRAM PENCARIAN AKAR PERSAMAAN\n";
    std::cout << " METODE BISECTION DAN SECANT\n";
    std::cout << std::string(72, '=') << "\n";

    FunctionDefinition function = inputFunction();

    std::cout << "\nFungsi yang diproses:\n";
    std::cout << function.description << "\n";

    std::cout << "\nPILIH METODE\n";
    std::cout << "1. Bisection\n";
    std::cout << "2. Secant\n";
    std::cout << "3. Jalankan dan bandingkan keduanya\n";

    int methodChoice = readInt("Pilihan: ", 1, 3);

    double firstValue = readDouble(
        methodChoice == 1
            ? "Masukkan batas bawah a: "
            : "Masukkan nilai awal x0: "
    );

    double secondValue = readDouble(
        methodChoice == 1
            ? "Masukkan batas atas b: "
            : "Masukkan nilai awal x1: "
    );

    double tolerance =
        readDouble("Masukkan toleransi, contoh 0.000001: ");

    int maximumIterations =
        readInt("Maksimum iterasi (1-1000): ", 1, 1000);

    if (methodChoice == 1) {
        RootResult result = bisection(
            function,
            firstValue,
            secondValue,
            tolerance,
            maximumIterations
        );
        printResultSummary("METODE BISECTION", result);
        return;
    }

    if (methodChoice == 2) {
        RootResult result = secant(
            function,
            firstValue,
            secondValue,
            tolerance,
            maximumIterations
        );
        printResultSummary("METODE SECANT", result);
        return;
    }

    RootResult bisectionResult = bisection(
        function,
        firstValue,
        secondValue,
        tolerance,
        maximumIterations
    );
    printResultSummary("METODE BISECTION", bisectionResult);

    RootResult secantResult = secant(
        function,
        firstValue,
        secondValue,
        tolerance,
        maximumIterations
    );
    printResultSummary("METODE SECANT", secantResult);

    printComparison(bisectionResult, secantResult);
}

int main() {
    try {
        bool repeat = true;

        while (repeat) {
            runProgram();
            repeat = readYesNo("\nJalankan perhitungan lain? (y/n): ");
        }

        std::cout << "\nProgram selesai.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "\nKesalahan: " << error.what() << "\n";
        return 1;
    }
}
