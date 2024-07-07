#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

// Function to split a string into tokens based on a delimiter
std::vector<std::string> split(const std::string &s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

void convertQGCToCustomFormat(const std::string &inputFile, const std::string &outputFile) {
    std::ifstream infile(inputFile);
    std::ofstream outfile(outputFile);
    
    if (!infile.is_open()) {
        std::cerr << "Error opening input file" << std::endl;
        return;
    }
    if (!outfile.is_open()) {
        std::cerr << "Error opening output file" << std::endl;
        return;
    }

    std::string line;
    std::getline(infile, line); // Skip the header line

    while (std::getline(infile, line)) {
        std::vector<std::string> parts = split(line, '\t');
        if (parts.size() < 12) {
            std::cerr << "Error: Line does not have enough parts" << std::endl;
            continue;
        }

        int frame = std::stoi(parts[2]); // Coordinate frame from input
        int command = std::stoi(parts[3]);
        int is_current = std::stoi(parts[1]);
        int autocontinue = std::stoi(parts[11]);
        float param1 = std::stof(parts[4]);
        float param2 = std::stof(parts[5]);
        float param3 = std::stof(parts[6]);
        float param4 = std::stof(parts[7]);
        double x_lat = std::stod(parts[8]);
        double y_long = std::stod(parts[9]);
        float z_alt = std::stof(parts[10]);

        outfile << frame << " " << command << " " << is_current << " " << autocontinue << " " 
                << param1 << " " << param2 << " " << param3 << " " << param4 << " " 
                << x_lat << " " << y_long << " " << z_alt << std::endl;
    }

    infile.close();
    outfile.close();
}

int main() {
    std::string inputFile = "/home/hari/edhitha_ws/src/kira/src/cam.waypoints";
    std::string outputFile = "/home/hari/edhitha_ws/src/kira/src/Random.waypoints";

    convertQGCToCustomFormat(inputFile, outputFile);

    std::cout << "Conversion complete. Output written to " << outputFile << std::endl;

    return 0;
}
