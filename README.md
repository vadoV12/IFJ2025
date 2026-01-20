IFJ / IAL Project – IFJ25 Compiler

This repository contains a school project created as part of the courses **IFJ** (Formal Languages and Compilers) and **IAL** (Algorithms) at **FIT VUT Brno**.

The goal of the project is to implement a compiler for the imperative language **IFJ25**, translating source code into the intermediate representation **IFJcode25**, according to the official assignment specification.

📌 Project Overview

- **Source language:** IFJ25  
- **Target language:** IFJcode25  
- **Implementation language:** C  
- **Input:** IFJ25 source code from standard input  
- **Output:** IFJcode25 code to standard output  

The compiler performs:
- lexical analysis
- syntactic analysis
- semantic checks
- code generation

Error handling and return codes strictly follow the assignment specification.

🧠 Key Features

- Dynamic typing support
- User-defined functions (including recursion)
- Static getters and setters
- Expression parsing with operator precedence
- Built-in functions defined in the `Ifj` namespace
- Symbol table implementation (AVL tree / hash table variant as required)

🗂️ Structure

The project is structured into multiple source files, each responsible for a specific part of the compiler (scanner, parser, semantic analysis, symbol table, code generation).

⚠️ Notes

- This project was developed for educational purposes.
- The implementation follows the official IFJ/IAL project requirements.
- No guarantees are provided regarding completeness or correctness outside the scope of the assignment.

Author

Project developed as part of a team assignment at FIT VUT Brno.
