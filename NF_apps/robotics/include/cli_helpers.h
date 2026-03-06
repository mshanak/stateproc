#include <iostream>
#include <string>
#include <stdexcept> // For exception handling

template <typename T>
void parseArgument(int argc, char *argv[], const std::string& paramName, T& var, T defaultValue) {
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == paramName) {
            if (i + 1 < argc) {
                if constexpr (std::is_same<T, std::string>::value) {
                    var = argv[i + 1];
                } else if constexpr (std::is_integral<T>::value) {
                    try {
                        var = static_cast<T>(std::stoi(argv[i + 1]));
                    } catch (const std::invalid_argument& e) {
                        std::cerr << "Invalid argument for parameter " << paramName << ": " << argv[i + 1] << std::endl;
                        var = defaultValue;
                        return;
                    } catch (const std::out_of_range& e) {
                        std::cerr << "Value out of range for parameter " << paramName << ": " << argv[i + 1] << std::endl;
                        var = defaultValue;
                        return;
                    }
                } else if constexpr (std::is_floating_point<T>::value) {
                    try {
                        var = static_cast<T>(std::stof(argv[i + 1]));
                    } catch (const std::invalid_argument& e) {
                        std::cerr << "Invalid argument for parameter " << paramName << ": " << argv[i + 1] << std::endl;
                        var = defaultValue;
                        return;
                    } catch (const std::out_of_range& e) {
                        std::cerr << "Value out of range for parameter " << paramName << ": " << argv[i + 1] << std::endl;
                        var = defaultValue;
                        return;
                    }
                } else {
                    std::cerr << "Unsupported type for parameter: " << paramName << std::endl;
                    var = defaultValue;
                    return;
                }
                return;
            } else {
                std::cerr << "Missing value for parameter: " << paramName << std::endl;
                var = defaultValue;
                return;
            }
        }
    }
    // Parameter not found, assign default value
    var = defaultValue;
}

template <typename T>
void parseArgument(int argc, char *argv[], const std::string& paramName, T& var) {
    parseArgument(argc, argv, paramName, var, T());
}
