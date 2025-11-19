# Space Shooter

A C++ application built with SFML 3.x library.

## Prerequisites

- **MSYS2** with MinGW-w64 toolchain
- **SFML 3.x** library
- **C++17** compatible compiler

## Installation & Setup

### Step 1: Install MSYS2

1. Download and install MSYS2 from [https://www.msys2.org/](https://www.msys2.org/)
2. Open **MSYS2 MinGW 64-bit** terminal
3. Update the package database:
   ```bash
   pacman -Syu
   ```
4. Close and reopen the terminal, then update again:
   ```bash
   pacman -Su
   ```

### Step 2: Install Required Packages

Install the MinGW-w64 toolchain and SFML:

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-sfml mingw-w64-x86_64-make
```

### Step 3: Clone the Repository

```bash
git clone https://github.com/yourusername/space-shooter.git
cd space-shooter
```

### Step 4: Compile the Application

Using g++ directly:
```bash
g++ -std=c++17 SpaceShooter.cpp -o SpaceShooter.exe -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio
```

Or create a Makefile (see below) and run:
```bash
make
```

### Step 5: Run the Application

```bash
./SpaceShooter.exe
```

## Makefile

Create a `Makefile` in your project directory:

```makefile
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LIBS = -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio
TARGET = SpaceShooter.exe
SOURCES = SpaceShooter.cpp

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET) $(LIBS)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
```

Build and run with:
```bash
make
make run
```

## Optional Files

### Fonts
Place one of these fonts in the same directory as the executable:
- `PressStart2P.ttf` (recommended)
- `arial.ttf` (fallback)

### Sound Files
Add these .wav files for audio support:
- `shoot.wav`
- `hit.wav`
- `gameover.wav`

The application runs without these files, but they provide additional functionality.

## Troubleshooting

### "Cannot open font file" warning
- The application will still run
- Add `PressStart2P.ttf` or `arial.ttf` to the application directory

### "SFML library not found" error
```bash
# Reinstall SFML
pacman -S mingw-w64-x86_64-sfml

# Ensure you're using MinGW 64-bit terminal
```

### "undefined reference" errors during compilation
- Verify all SFML libraries are linked: `-lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio`
- Check SFML installation: `pacman -Qs sfml`

## Quick Start

```bash
# Install dependencies
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-sfml

# Clone and build
git clone https://github.com/yourusername/space-shooter.git
cd space-shooter
g++ -std=c++17 SpaceShooter.cpp -o SpaceShooter.exe -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio

# Run
./SpaceShooter.exe
```
