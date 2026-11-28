FROM gcc:14
WORKDIR /app
RUN apt-get update && apt-get install -y --no-install-recommends curl ca-certificates \
    && rm -rf /var/lib/apt/lists/*
RUN mkdir -p include
RUN curl -fsSL https://raw.githubusercontent.com/yhirose/cpp-httplib/v0.18.3/httplib.h -o include/httplib.h
RUN curl -fsSL https://raw.githubusercontent.com/nlohmann/json/v3.12.0/single_include/nlohmann/json.hpp -o include/json.hpp
COPY main.cpp .
RUN g++ -std=c++20 -O2 -pthread -Iinclude main.cpp -o server
USER 10001
CMD ["./server"]
