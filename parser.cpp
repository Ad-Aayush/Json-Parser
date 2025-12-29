#include <iostream>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#define LOG(x) std::cerr << x << "\n";

struct Object;
struct Array;
std::pair<std::optional<Object>, int> parseObj(const std::string &, int);

using Value =
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

struct Array {
  std::vector<Value> arr;
};

// Json is key value pairs in {}
struct Object {
  std::unordered_map<std::string, Value> members;
};

int findNextIndex(const std::string &str, int curr) {
  int sz = str.size();
  for (; curr < sz; curr++) {
    if (str[curr] != ' ' && str[curr] != '\n' && str[curr] != '\t') {
      return curr;
    }
  }
  return curr;
}

int findValEnd(const std::string &str, int curr) {
  int sz = str.size();
  for (; curr < sz; curr++) {
    if (str[curr] == ' ' || str[curr] == '\n' || str[curr] == '\t' ||
        str[curr] == ',' || str[curr] == '}') {
      return curr;
    }
  }
  return curr;
}

std::pair<std::optional<double>, int> parseNum(const std::string &str,
                                               int index = 0) {
  std::string parsedStr;
  int endIndex = findValEnd(str, index);

  // Optional -
  if (str[index] == '-') {
    parsedStr += str[index++];
  }

  // Integer part
  std::string integerPart;
  for (; index < endIndex && isdigit(str[index]); index++) {
    integerPart += str[index];
  }
  if (integerPart.size() == 0 ||
      (integerPart[0] == '0' && integerPart.size() != 1)) {
    LOG("Number must have an integer part without leading zeros.");
    return {std::nullopt, index};
  }
  parsedStr += integerPart;

  // Optional decimal part
  if (index < endIndex && str[index] == '.') {
    parsedStr += str[index++];
    std::string decimalPart;
    for (; index < endIndex && isdigit(str[index]); index++) {
      decimalPart += str[index];
    }
    if (decimalPart.size() == 0) {
      LOG("There must be some number after decimal point.");
      return {std::nullopt, index};
    }
    parsedStr += decimalPart;
  }

  // Optional Exponent
  if (index < endIndex && (str[index] == 'e' || str[index] == 'E')) {
    parsedStr += str[index++];

    // Optional Sign
    if (index < endIndex && (str[index] == '+' || str[index] == '-')) {
      parsedStr += str[index++];
    }
    std::string expNumber;
    for (; index < endIndex && isdigit(str[index]); index++) {
      expNumber += str[index];
    }
    if (expNumber.size() == 0) {
      LOG("There must be some number after exponent.");
      return {std::nullopt, index};
    }
    parsedStr += expNumber;
  }

  if (index != endIndex) {
    LOG("Invalid Characters ahead of number.");
    LOG(str[index]);
    return {std::nullopt, index};
  }

  return {std::stod(parsedStr), index};
}

std::pair<std::optional<std::string>, int> parseStr(const std::string &str,
                                                    int index = 0) {
  std::string parsedStr;

  if (str[index++] != '"') {
    LOG("String must be enclosed in \"");
    return {std::nullopt, index};
  }
  int sz = str.size();
  for (; index < sz && str[index] != '"'; index++) {
    parsedStr += str[index];
  }

  if (index == sz) {
    LOG("Reached end of Input without closing the string");
    return {std::nullopt, index};
  }

  return {parsedStr, index + 1};
}

std::pair<std::optional<Value>, int> parseValue(const std::string &str,
                                                int index = 0) {
  Value val;
  if (str[index] == '{') { // Object
    auto [maybeObj, endIndex] = parseObj(str, index);
    if (maybeObj.has_value()) {
      val = *maybeObj;
      index = endIndex;
    }
  } else if (str[index] == '"') { // String
    auto [maybeStr, endIndex] = parseStr(str, index);
    if (maybeStr.has_value()) {
      val = *maybeStr;
      index = endIndex;
    }
  } else {
    int endIndex = findValEnd(str, index);
    std::string valStr = str.substr(index, endIndex - index);
    // LOG(valStr);
    if (valStr == "null") { // Null
      val = nullptr;
      index = endIndex;
    } else if (valStr == "true") { // Bool - true
      val = true;
      index = endIndex;
    } else if (valStr == "false") { // Bool - false
      val = false;
      index = endIndex;
    } else {
      auto [maybeNum, _] = parseNum(str, index);
      if (maybeNum.has_value()) {
        val = *maybeNum;
        index = endIndex;
      } else {
        LOG("Tried to parse as double but failed...");
        return {std::nullopt, index};
      }
    }
  }
  return {val, index};
}

std::pair<std::optional<Object>, int> parseObj(const std::string &str,
                                               int index = 0) {
  Object obj;

  // must start with a {
  index = findNextIndex(str, index);
  if (str[index++] != '{') {
    LOG("Object must start with a {");
    return {std::nullopt, index};
  }

  bool isEmpty = true;

  // get the key-value pairs
  while (true) {
    index = findNextIndex(str, index);
    if (str[index] == '}' && isEmpty) {
      break;
    }

    // key must be enclosed in ""
    std::string key;
    auto [maybeKey, keyEndIndex] = parseStr(str, index);
    if (!maybeKey.has_value()) {
      return {std::nullopt, index};
    }
    key = *maybeKey;
    index = keyEndIndex;

    // key ':' value
    index = findNextIndex(str, index);
    if (str[index++] != ':') {
      LOG("Key and Value must be separated by :");
      return {std::nullopt, index};
    }

    // value
    index = findNextIndex(str, index);
    auto [maybeValue, valueEndIndex] = parseValue(str, index);
    if (!maybeValue.has_value()) {
      return {std::nullopt, index};
    }
    obj.members.insert({key, *maybeValue});
    index = valueEndIndex;
    isEmpty = false;

    // if next char is , continue the loop, else exit
    index = findNextIndex(str, index);
    if (str[index] != ',') {
      break;
    } else {
      index++;
    }
  }

  if (str[index++] != '}') {
    LOG("Object must end with a }");
    return {std::nullopt, index};
  }

  return {obj, index};
}

std::pair<std::optional<Object>, int> parseStrAsObj(const std::string &str) {
  int sz = str.size();
  auto [maybeObj, index] = parseObj(str);

  if (!maybeObj.has_value()) {
    return {std::nullopt, index};
  }

  for (; index < sz; ++index) {
    if (str[index] != ' ' && str[index] != '\n' && str[index] != '\t') {
      return {std::nullopt, index};
    }
  }
  return {*maybeObj, index};
}