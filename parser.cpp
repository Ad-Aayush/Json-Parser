#include <iostream>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#define LOG(x) std::cerr << x << "\n";

struct Object;
struct Array;
using Value =
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;
struct Array {
  std::vector<Value> arr;
};

// Json is key value pairs in {}
struct Object {
  std::unordered_map<std::string, Value> members;
};

std::pair<std::optional<Object>, int> parseObj(const std::string &, int);
std::pair<std::optional<Value>, int> parseValue(const std::string &, int);

bool is_ws(char c) { return c == ' ' || c == '\n' || c == '\t' || c == '\r'; }

int findNextIndex(const std::string &str, int curr) {
  int sz = str.size();
  for (; curr < sz; curr++) {
    if (!is_ws(str[curr])) {
      return curr;
    }
  }
  return curr;
}

int findValEnd(const std::string &str, int curr) {
  int sz = str.size();
  for (; curr < sz; curr++) {
    if (is_ws(str[curr]) || str[curr] == ',' || str[curr] == '}' ||
        str[curr] == ']') {
      return curr;
    }
  }
  return curr;
}

std::pair<std::optional<double>, int> parseNum(const std::string &str,
                                               int index = 0) {
  std::string parsedStr;
  int sz = str.size();
  if (index >= sz) {
    LOG("Expected a number");
    return {std::nullopt, index};
  }
  int endIndex = findValEnd(str, index);

  // Optional -
  if (str[index] == '-') {
    parsedStr += str[index++];
  }

  // Integer part
  std::string integerPart;
  for (; index < endIndex && (str[index] >= '0' && str[index] <= '9');
       index++) {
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
    for (; index < endIndex && (str[index] >= '0' && str[index] <= '9');
         index++) {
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
    for (; index < endIndex && (str[index] >= '0' && str[index] <= '9');
         index++) {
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
  int sz = str.size();
  if (index >= sz) {
    LOG("Incomplete structure");
    return {std::nullopt, index};
  }

  if (str[index++] != '"') {
    LOG("String must be enclosed in \"");
    return {std::nullopt, index};
  }
  for (; index < sz && str[index] != '"'; index++) {
    parsedStr += str[index];
  }

  if (index == sz) {
    LOG("Reached end of Input without closing the string");
    return {std::nullopt, index};
  }

  return {parsedStr, index + 1};
}

std::pair<std::optional<Array>, int> parseArray(const std::string &str,
                                                int index = 0) {
  Array arr;
  int sz = str.size();

  // must start with a [
  index = findNextIndex(str, index);
  if (index >= sz || str[index++] != '[') {
    LOG("Array must start with a [");
    return {std::nullopt, index};
  }

  bool isEmpty = true;

  while (true) {
    index = findNextIndex(str, index);
    if (index >= sz) {
      LOG("Incomplete structure");
      return {std::nullopt, index};
    }
    if (str[index] == ']' && isEmpty) {
      break;
    }

    // value
    index = findNextIndex(str, index);
    if (index >= sz) {
      LOG("Incomplete structure");
      return {std::nullopt, index};
    }
    auto [maybeValue, valueEndIndex] = parseValue(str, index);
    if (!maybeValue.has_value()) {
      return {std::nullopt, index};
    }
    arr.arr.push_back(*maybeValue);
    index = valueEndIndex;
    isEmpty = false;

    // if next char is , continue the loop, else exit
    index = findNextIndex(str, index);
    if (index >= sz) {
      LOG("Incomplete structure");
      return {std::nullopt, index};
    }
    if (str[index] != ',') {
      break;
    } else {
      index++;
    }
  }

  if (index >= sz || str[index++] != ']') {
    LOG("Array must end with a ]");
    return {std::nullopt, index};
  }

  return {arr, index};
}

std::pair<std::optional<Value>, int> parseValue(const std::string &str,
                                                int index = 0) {
  Value val;
  int sz = str.size();
  index = findNextIndex(str, index);
  if (index >= sz) {
    LOG("Incomplete structure");
    return {std::nullopt, index};
  }
  if (str[index] == '{') { // Object
    auto [maybeObj, endIndex] = parseObj(str, index);
    if (!maybeObj.has_value()) {
      return {std::nullopt, index};
    }
    val = *maybeObj;
    index = endIndex;

  } else if (str[index] == '"') { // String
    auto [maybeStr, endIndex] = parseStr(str, index);
    if (!maybeStr.has_value()) {
      return {std::nullopt, index};
    }
    val = *maybeStr;
    index = endIndex;
  } else if (str[index] == '[') {
    auto [maybeArray, endIndex] = parseArray(str, index);
    if (!maybeArray.has_value()) {
      return {std::nullopt, index};
    }
    val = *maybeArray;
    index = endIndex;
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
      auto [maybeNum, numEndIndex] = parseNum(str, index);
      if (maybeNum.has_value()) {
        val = *maybeNum;
        index = numEndIndex;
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
  int sz = str.size();

  // must start with a {
  index = findNextIndex(str, index);
  if (index >= sz || str[index++] != '{') {
    LOG("Object must start with a {");
    return {std::nullopt, index};
  }

  bool isEmpty = true;

  // get the key-value pairs
  while (true) {
    index = findNextIndex(str, index);
    if (index >= sz) {
      LOG("Incomplete structure");
      return {std::nullopt, index};
    }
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
    if (index >= sz) {
      LOG("Incomplete structure");
      return {std::nullopt, index};
    }
    if (str[index++] != ':') {
      LOG("Key and Value must be separated by :");
      return {std::nullopt, index};
    }

    // value
    index = findNextIndex(str, index);
    if (index >= sz) {
      LOG("Incomplete structure");
      return {std::nullopt, index};
    }
    auto [maybeValue, valueEndIndex] = parseValue(str, index);
    if (!maybeValue.has_value()) {
      return {std::nullopt, index};
    }
    obj.members.insert({key, *maybeValue});
    index = valueEndIndex;
    isEmpty = false;

    // if next char is , continue the loop, else exit
    index = findNextIndex(str, index);
    if (index >= sz) {
      LOG("Incomplete structure");
      return {std::nullopt, index};
    }
    if (str[index] != ',') {
      break;
    } else {
      index++;
    }
  }

  if (index >= sz || str[index++] != '}') {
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
    if (!is_ws(str[index])) {
      return {std::nullopt, index};
    }
  }
  return {*maybeObj, index};
}