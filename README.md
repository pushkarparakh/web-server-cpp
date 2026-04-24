# WebServerCpp

Welcome to my custom-built HTTP server.

I've always been fascinated by how heavy-duty servers like **Nginx** and **Node.js** handle thousands of users at exactly the same time without crashing. To actually understand what happens under the hood, I decided to build one entirely from scratch using **C++17**.

No massive web frameworks, no bloated libraries, just raw Linux sockets, memory management, and C++ threading.

---

## How It Actually Works

When you build a basic web server, the easiest way is to spawn a new thread for every single user. The problem? If 10,000 people connect, your computer tries to create 10,000 threads and immediately runs out of RAM and crashes.

To fix that, this project uses the **Reactor Pattern** (the same secret sauce Node.js and Redis use!):

1. **The Epoll Event Loop**: Instead of actively waiting for users, we use Linux's `epoll` system. It lets our server safely "go to sleep" and begs the operating system: _"Hey Linux, wake me up ONLY when someone actually sends data."_
2. **The Thread Pool**: Once a user is ready, the main loop throws that user's connection into a bounded task queue.
3. **The Workers**: I created a pool of 4 heavily optimized worker threads. They wake up, grab the user from the queue, parse their raw HTTP text, and send back the HTML page instantly.

Here is a visual breakdown of that architecture:

```mermaid
flowchart LR
    classDef plain fill:#fff,stroke:#000,stroke-width:2px,color:#000;

    A[User's Browser] --> B[Epoll Event Loop]
    B -->|Grabs Connection| C[Task Queue]
    C -->|Handed off to| D[Thread Pool Worker]
    D --> E[Custom HTTP Parser]
    E --> F[Reads static/index.html]
    F --> G[Sends back 200 OK]

    class A,B,C,D,E,F,G plain;
```

---

## Performance & Benchmarks

Because this server skips all the heavy middleware of modern frameworks and talks almost directly to the Linux kernel, it is incredibly fast.

I tested it using **ApacheBench (ab)** to simulate a massive traffic spike:

- **Connections:** 1,000 users hitting the server in the exact same millisecond.
- **Total Requests:** 50,000 total loads.

![Benchmark Results](assets/benchmark.png)

**Result:** Zero dropped connections, zero failed requests, and it handled the entire load test in just milliseconds.

---

## Try It Yourself

Want to run this on your own machine? It's super easy. You only need a standard C++ compiler (GCC 8+) and CMake.

### 1. Build from Source

```bash
git clone https://github.com/YOUR_USERNAME/web-server-cpp.git
cd web-server-cpp

# Create a clean folder for our compiled code
mkdir build && cd build

# Tell CMake to optimize this for maximum speed
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

### 2. Turn it On

You can optionally tell it which port to use and how many worker threads to spawn. Let's use port 8080 and 4 threads:

```bash
# Don't forget to run this from the main project folder!
cd ..
./build/server 8080 4
```

### 3. See it Live

Open your favorite web browser and navigate to `http://localhost:8080/`. You'll see the custom HTML page successfully served straight from C++!

![Browser View](assets/browser.png)

---

## Memory Safety (No Leaks!)

Because this is C++, there is no garbage collector cleaning up after me. If I forget to free a socket or accidentally lose track of a pointer, the server will slowly consume RAM until the computer dies.

To prove this server is production-ready, I rigorously profiled it using **AddressSanitizer (ASAN)**.

If you want to test the memory safety yourself:

```bash
cd build
rm -rf *
cmake -DENABLE_ASAN=ON ..
make -j$(nproc)
cd ..
./build/server 8080 4
```

Hit the server with a ton of traffic, then press `Ctrl+C`. The server will cleanly join all threads, drain the task queue, and exit with **zero memory leaks reported**.

![Address Sanitizer Memory Proof](assets/sanitizer.png)

---

## License

This project is completely open-source under the MIT License. Feel free to fork it, break it, and learn from it!
