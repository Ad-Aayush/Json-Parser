#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

struct Object;
struct Array;

using Value = std::variant<std::nullptr_t, bool, double, std::string,
                           std::unique_ptr<Array>, std::unique_ptr<Object>>;

struct Array {
  std::vector<Value> arr;
};

// Json is key value pairs in {}
struct Object {
  std::unordered_map<std::string, Value> members;
};

int findNextIndex(const std::string &str, int curr) {
  for (; curr < str.size(); curr++) {
    if (str[curr] != ' ' && str[curr] != '\n' && str[curr] != '\t') {
      return curr;
    }
  }
  return curr;
}

int findValEnd(const std::string &str, int curr) {
  for (; curr < str.size(); curr++) {
    if (str[curr] == ' ' || str[curr] == '\n' || str[curr] == '\t' ||
        str[curr] == ',' || str[curr] == '}') {
      return curr;
    }
  }
  return curr;
}

std::optional<Object> parseObj(const std::string &str) {
  Object obj;

  // must start with a {
  int index = findNextIndex(str, 0);
  if (str[index++] != '{') {
    return std::nullopt;
  }

  // get the key-value pairs
  while (true) {
    index = findNextIndex(str, index);

    // key must be enclosed in ""
    if (str[index++] != '"') {
      return std::nullopt;
    }
    std::string key;
    for (; index < str.size() && str[index] != '"'; index++) {
      key += str[index];
    }
    if (index == str.size()) {
      return std::nullopt;
    }
    ++index;

    // key ':' value
    index = findNextIndex(str, index);
    if (str[index++] != ':') {
      return std::nullopt;
    }

    // value
    index = findNextIndex(str, index);
    int endIndex = findValEnd(str, index) - 1;
    std::string valStr = str.substr(index, endIndex - index + 1);
    double val = std::stod(valStr);
    obj.members.insert({key, val});
    index = endIndex + 1;

    // if next char is , continue the loop, else exit
    index = findNextIndex(str, index);
    if (str[index] != ',') {
      break;
    } else {
      index++;
    }
  }

  if (str[index] != '}') {
    return std::nullopt;
  }

  return obj;
}

int main() {
  std::ifstream in("inp.txt");
  if (!in) {
    std::cerr << "Failed to open inp.txt\n";
    return 1;
  }
  std::ostringstream ss;
  ss << in.rdbuf();

  std::optional<Object> parsedObj = parseObj(ss.str());

  if (parsedObj.has_value()) {
    std::cout << "Success\n";
  } else {
    std::cout << "Error\n";
  }
}
