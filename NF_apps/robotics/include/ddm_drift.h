/***
This class is inspired by  https://github.com/online-ml/river/blob/main/river/drift/binary/ddm.py
*/

#include <iostream>
#include <vector>
#include <cmath>

namespace robotics
{
    class DDM {
    private:
        int min_samples; // Minimum number of samples to start detecting drift
        int n;           // Number of samples processed
        int num_errors;  // Number of errors observed
        double p;        // Error rate
        double p_min;    // Minimum error rate
        double s_min;    // Standard deviation at p_min
        double warning_threshold; // Warning level threshold
        double drift_threshold;   // Drift level threshold

    public:
        DDM(int min_samples = 30, double warning_level = 2.0, double drift_level = 3.0)
            : min_samples(min_samples), n(0), num_errors(0), p(0.0), p_min(1.0), s_min(0.0),
            warning_threshold(warning_level), drift_threshold(drift_level) {}

        // Update the DDM with a new sample (true if prediction is correct, false otherwise)
        bool update(bool correct, double& model_accuracy) {
            n++;
            if (!correct) {
                num_errors++;
            }
            p = static_cast<double>(num_errors) / n; // Update error rate

            if (n < min_samples) {
                return false; // Wait until minimum samples are processed
            }

            double s = std::sqrt(p * (1 - p) / n); // Standard deviation of error rate

            if (p + s < p_min) {
                p_min = p;
                s_min = s;
            }

            // Check for warning or drift
            if (p + s > p_min + warning_threshold * s_min) {
                std::cout << "Warning: Potential drift detected at sample " << n << std::endl;
            }
            if (p + s > p_min + drift_threshold * s_min) {
                std::cout << "Drift detected at sample " << n << "! Resetting model accuracy." << std::endl;
                model_accuracy = 1.0 - p; // Update model accuracy based on current error rate
                reset(); // Reset DDM after detecting drift
                return true; // Indicate that drift was detected
            }
            return false; // No drift detected
        }

        // Reset DDM to initial state
        void reset() {
            n = 0;
            num_errors = 0;
            p = 0.0;
            p_min = 1.0;
            s_min = 0.0;
        }
    };
}
