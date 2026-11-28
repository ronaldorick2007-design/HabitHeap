FROM gcc:14
WORKDIR /app
COPY main.cpp .
RUN g++ -std=c++17 main.cpp -o server
CMD ["./server"]
