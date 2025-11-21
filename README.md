# 392 Trivia — TCP Multiplayer Quiz Game (C)

A small multiplayer trivia game built in C using TCP sockets. One program runs as the server (game host), and up to **3 clients** (players) connect from the terminal to answer questions. Once everyone joins, the game runs through a question file, keeps score, and announces a winner.

---

## Files

- **server.c** — Hosts the trivia game, accepts connections, sends questions, scores answers, and declares a winner.  
- **client.c** — Connects to the server, submits your name, and lets you answer questions via terminal input.  
- **Makefile** — Builds server and client, plus clean.  
- **questions.txt / qshort.txt** — Trivia question files used by the server.

---

## Build

**Requirements:** `gcc` on a Unix-like system (Linux/macOS).

```bash
make
```

This produces:
- `./server`
- `./client`

Clean build artifacts:

```bash
make clean
```

---

## Run the game

### 1) Start the server

```bash
./server
```

**Optional flags:**

```bash
./server -f <question_file> -i <ip_address> -p <port_number> -h
```

**Defaults**
- Question file: `qshort.txt`
- IP address: `127.0.0.1`
- Port: `2555`


**Example:**

```bash
./server -f questions.txt -i 127.0.0.1 -p 2555
```

The server waits until **3 players connect and submit their names**, then starts the quiz.

---

### 2) Start clients (three terminals)

Open **3 different terminals** and run:

```bash
./client
```

**Optional flags:**

```bash
./client -i <ip_address> -p <port_number> -h
```

**Defaults**
- IP address: `127.0.0.1`
- Port: `2555`

**Example:**

```bash
./client -i 127.0.0.1 -p 2555
```

Each client will be prompted for a name and then wait for questions.

---

## How gameplay works

- The server waits for **exactly 3 clients** to connect.
- Each question is broadcast to all players with **3 options**.
- Players answer by typing **1**, **2**, or **3**.
- **Only the first answer received by the server counts** for scoring that question.

**Scoring**
- Correct answer: **+1**
- Wrong answer: **−1**

After all questions, the highest score wins. If there’s a tie, the **first highest found** is chosen.

---

## Question file format

Each question block uses **4 lines**:

1. Prompt line (the question text)  
2. Options line — **exactly 3 options** separated by spaces or tabs  
3. Answer line — must match **one of the options exactly**  
4. Blank line separator  

**Example:**

```txt
Who sang the title song for the latest Bond film, No Time to Die?
Adele Sam_Smith Billie_Eilish
Billie_Eilish

Which city is home to the Brandenburg Gate?
Vienna Zurich Berlin
Berlin
```

**Important rules**
- Options must be **single tokens** (no spaces). Use underscores if needed.
- The answer line must match one option **exactly**, or the server will exit with an error.

---

## Notes / limitations

- Player count is fixed at **3** (`MAX_CONNECTIONS`).
- There is **no answer timeout**; the server waits until someone responds.
- If a client disconnects mid-game, the server prints a warning and continues.

---

Credits to Systems Programming, 3rd Edition by Shudong Hao.
