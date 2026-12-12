#include <algorithm>
#include <iostream>
#include <limits>
#include <thread>
#include <vector>

#include "CRC32.hpp"
#include "IO.hpp"


void replaceLastFourBytes(std::vector<char>& data, uint32_t value) {
  std::copy_n(reinterpret_cast<const char*>(&value), 4, data.end() - 4);
}

void worker(int id, uint32_t start, uint32_t end, uint32_t targetCrc,
            uint32_t invertedPrefix, std::vector<char> baseData,
            size_t prefixSize, std::vector<char>& result) {
  for (uint32_t i = start; i < end; ++i) {
    replaceLastFourBytes(baseData, i);

    uint32_t currentCrc =
        crc32(baseData.data() + prefixSize, 4, invertedPrefix);

    if (currentCrc == targetCrc) {
      std::cout << "Помощник " << id << " нашел число: " << i << "\n";
      result = baseData;
      return;
    }
  }
}

std::vector<char> hack(const std::vector<char>& original,
                       const std::string& injection) {
  const uint32_t originalCrc32 = crc32(original.data(), original.size());

  std::vector<char> result(original.size() + injection.size() + 4);
  auto it = std::copy(original.begin(), original.end(), result.begin());
  std::copy(injection.begin(), injection.end(), it);

  size_t prefixSize = original.size() + injection.size();
  uint32_t prefixCrc = crc32(result.data(), prefixSize);
  uint32_t invertedPrefix = ~prefixCrc;

  const uint32_t maxVal = std::numeric_limits<uint32_t>::max();
  uint32_t chunk = maxVal / 4;

  std::vector<char> vec1, vec2, vec3, vec4;

  std::thread helper1(worker, 1, 0, chunk, originalCrc32, invertedPrefix,
                      result, prefixSize, std::ref(vec1));
  std::thread helper2(worker, 2, chunk, chunk * 2, originalCrc32,
                      invertedPrefix, result, prefixSize, std::ref(vec2));
  std::thread helper3(worker, 3, chunk * 2, chunk * 3, originalCrc32,
                      invertedPrefix, result, prefixSize, std::ref(vec3));
  std::thread helper4(worker, 4, chunk * 3, maxVal, originalCrc32,
                      invertedPrefix, result, prefixSize, std::ref(vec4));

  helper1.join();
  helper2.join();
  helper3.join();
  helper4.join();

  for (auto* r : {&vec1, &vec2, &vec3, &vec4}) {
    if (!r->empty()) {
      std::cout << "Success\n";
      return *r;
    }
  }

  throw std::logic_error("Can't hack");
}

int main(int argc, char** argv) {
  setlocale(LC_ALL, "RU");

  if (argc != 3) {
    std::cerr << "Call with two args: " << argv[0]
              << " <input file> <output file>\n";
    return 1;
  }

  try {
    const std::vector<char> data = readFromFile(argv[1]);
    const std::vector<char> badData = hack(data, "He-he-he");
    writeToFile(argv[2], badData);
  } catch (std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 2;
  }
  return 0;
}