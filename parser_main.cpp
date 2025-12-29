#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

#include "parser.cpp"

int main(int argc, char **argv) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <path-to-json-file>\n";
    return 2;
  }

  const std::string path = argv[1];
  std::ifstream in(path);
  if (!in) {
    std::cerr << "Failed to open: " << path << "\n";
    return 2;
  }

  std::ostringstream ss;
  ss << in.rdbuf();
  const std::string input = ss.str();

  auto [parsedObj, _] = parseStrAsObj(input);

  if (parsedObj.has_value()) {
    std::cout << "Success\n";
    return 0;
  } else {
    std::cout << "Error\n";
    return 1;
  }
}
