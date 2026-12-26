# MP3 Tag Reader and Editor Using C

A command-line application developed in C to read, display and edit metadata tags in MP3 audio files using the ID3v2.3.0 format.

The application provides two modes: View Mode to display existing MP3 metadata and Edit Mode to modify selected metadata fields through command-line arguments.

## Features

- **View Mode (`-v`)** – Reads and displays MP3 metadata.
- **Edit Mode (`-e`)** – Modifies selected metadata fields.
- **ID3v2.3.0 Support** – Supports reading and editing ID3v2.3.0 metadata.
- **Metadata Extraction** – Displays Title, Artist, Album, Year and Genre.
- **Six Editing Options** – Supports editing Title, Artist, Album, Year, Genre and Composer.
- **ID3 Header Validation** – Validates the MP3 ID3 header before processing.
- **Frame Processing** – Reads and processes ID3 frame headers to access metadata.
- **Command-Line Interface** – Accepts operation modes and editing options through command-line arguments.
- **Error Handling** – Handles invalid arguments, unsupported operations and file-processing errors.

## Supported Metadata Fields

The application supports the following ID3 frame identifiers:

| Command Option | ID3 Frame ID | Metadata Field |
|---|---|---|
| `-t` | `TIT2` | Title |
| `-a` | `TPE1` | Artist |
| `-A` | `TALB` | Album |
| `-y` | `TYER` | Year |
| `-g` | `TCON` | Genre |
| `-c` | `TCOM` | Composer |

## Getting Started

### Prerequisites

- GCC compiler
- Linux environment or compatible command-line environment
- MP3 audio file with supported ID3v2.3.0 metadata

### Clone the Repository

```bash
git clone <your-github-repository-url>
cd MP3_Tag_Read_Edit
```

### Compile

```bash
gcc -Wall -Wextra main.c view.c edit.c -o mp3_tag_reader
```

## Usage

### 1. View MP3 Tags

Use the `-v` option to display the metadata of an MP3 file.

```bash
./mp3_tag_reader -v sample.mp3
```

**Sample Output**

```text
MP3 Tag Information
-------------------
ID3 Version: 2.3.0
Tag size: 264601 bytes

Title: Sunnysunny
Artist: Yo Yo Honey Singh
Album: Yaariyan
Year: 2013
Genre: Bollywood Music
```

### 2. Edit MP3 Tags

Use the `-e` option followed by the metadata option, new value and MP3 filename.

**General Syntax**

```bash
./mp3_tag_reader -e <option> <new_value> <file.mp3>
```

**Edit Title**

```bash
./mp3_tag_reader -e -t "New Song Title" sample.mp3
```

**Edit Artist**

```bash
./mp3_tag_reader -e -a "New Artist" sample.mp3
```

**Edit Album**

```bash
./mp3_tag_reader -e -A "New Album" sample.mp3
```

**Edit Year**

```bash
./mp3_tag_reader -e -y "2026" sample.mp3
```

**Edit Genre**

```bash
./mp3_tag_reader -e -g "Rock" sample.mp3
```

**Edit Composer**

```bash
./mp3_tag_reader -e -c "New Composer" sample.mp3
```

### 3. Verify Updated Tags

After editing, use View Mode to verify the updated metadata.

```bash
./mp3_tag_reader -v sample.mp3
```

## Project Structure

| File | Description |
|---|---|
| `main.c` | Handles command-line arguments and selects the operation mode. |
| `view.c` | Implements MP3 metadata reading and displaying operations. |
| `view.h` | Contains view-related structure and function declarations. |
| `edit.c` | Implements MP3 metadata editing operations. |
| `edit.h` | Contains edit-related structure and function declarations. |
| `types.h` | Defines operation types using an enumeration. |
| `common.h` | Defines common constants used in the project. |

## Concepts Used

- C Programming
- Structures and Enumerations
- Pointers and Functions
- File Handling
- Binary File Processing
- Command-Line Argument Handling
- String Handling
- Bitwise Operations
- Modular Programming
- Header Files and Multi-file Compilation

## Key Challenges and Learnings

- Understood the structure of ID3v2.3.0 metadata in MP3 files.
- Learned to read and process ID3 headers and frame headers.
- Implemented metadata extraction using ID3 frame identifiers.
- Practised modifying metadata and updating MP3 tag information.
- Gained experience with binary file handling, file pointers and file operations.
- Improved understanding of modular programming and command-line argument validation.

## Limitations

- Supports ID3v2.3.0 metadata only.
- Extended ID3 headers are not supported.
- Only the six listed metadata fields are supported for editing.
- ID3v2.4.0 and other ID3 versions are not supported.

## Future Improvements

- Add support for ID3v2.4.0.
- Support additional metadata fields.
- Improve handling of corrupted and unsupported MP3 files.
- Add support for extended ID3 headers.
- Improve metadata validation and error reporting.
