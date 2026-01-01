## ⚠️ Important Note About Project Structure

This project is intentionally designed with a **modular structure**.

The application uses **two different languages for different responsibilities**:
- **Python** handles voice input and speech recognition
- **C++** handles task management logic and processing

These components do not run as a single monolithic program.  
Instead, they communicate through **text files**, which is why the source code is organized into separate folders.

If the repository structure appears fragmented at first glance, this is by design and helps maintain **clarity, separation of concerns, and easier maintenance**.
