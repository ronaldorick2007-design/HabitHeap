
FROM gcc:14

WORKDIR /app

RUN apt-get update && apt-get install -y \
    libssl-dev curl \
    && rm -rf /var/lib/apt/lists/*

RUN mkdir -p include

RUN curl -L https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h \
    -o include/httplib.h

RUN curl -L https://raw.githubusercontent.com/nlohmann/json/develop/single_include/nlohmann/json.hpp \
    -o include/json.hpp

COPY main.cpp .
COPY public ./public

RUN g++ -std=c++20 -pthread -Iinclude main.cpp -o server

CMD ["./server"]
