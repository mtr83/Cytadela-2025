#!/usr/bin/env python3
"""
FAR Archive Extraction Tool for Cytadela
Extracts TGA textures from .far archives for AI upscaling.

FAR Format (based on farread.cpp):
- Header (20 bytes): fileId(2), fileVer(2), fileSize(4), filesQuantity(4), reserved(8)
- Root entries (20 bytes each): offset(4), size(4), type(2), nameLen(2), reserved(8)
- File names follow each entry (nameLen bytes)
- File data at specified offsets

Usage: python far_extract.py <archive.far> [output_dir]
"""

import struct
import os
import sys
from pathlib import Path

# FAR format constants
FAR_FILE_ID = 0x141
FAR_FILE_VER = 100

# File types
FAR_FMT_TGA = 3
FAR_FMT_WAV = 10
FAR_FMT_MP3 = 11

FILE_TYPES = {
    FAR_FMT_TGA: 'tga',
    FAR_FMT_WAV: 'wav',
    FAR_FMT_MP3: 'mp3',
}


def read_far_header(f):
    """Read and validate FAR archive header."""
    data = f.read(20)
    if len(data) < 20:
        raise ValueError("File too small to be a valid FAR archive")
    
    # Format: fileId(2), fileVer(2), fileSize(4), filesQuantity(4), reserved1(4), reserved2(4) = 20 bytes
    file_id, file_ver, file_size, files_qty, reserved1, reserved2 = struct.unpack('<HHIiII', data)
    
    # Validate header
    if file_id != FAR_FILE_ID:
        raise ValueError(f"Invalid file ID: {hex(file_id)}, expected {hex(FAR_FILE_ID)}")
    if file_ver != FAR_FILE_VER:
        raise ValueError(f"Invalid file version: {file_ver}, expected {FAR_FILE_VER}")
    
    return {
        'file_id': file_id,
        'file_ver': file_ver,
        'file_size': file_size,
        'files_qty': files_qty,
    }


def read_root_entry(f):
    """Read a single root entry from the FAR archive."""
    data = f.read(20)
    if len(data) < 20:
        raise ValueError("Unexpected end of file reading root entry")
    
    offset, size, file_type, name_len, reserved1, reserved2 = struct.unpack('<IIHH II', data)
    
    # Read filename
    name_data = f.read(name_len)
    if len(name_data) < name_len:
        raise ValueError("Unexpected end of file reading filename")
    
    # Decode filename (null-terminated string)
    filename = name_data.decode('latin-1').rstrip('\x00')
    
    return {
        'offset': offset,
        'size': size,
        'file_type': file_type,
        'filename': filename,
    }


def extract_far(far_path, output_dir, file_filter=None):
    """
    Extract all files from a FAR archive.
    
    Args:
        far_path: Path to the .far archive
        output_dir: Directory to extract files to
        file_filter: Optional list of file types to extract (e.g., [FAR_FMT_TGA])
    
    Returns:
        List of extracted file paths
    """
    far_path = Path(far_path)
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    extracted = []
    
    with open(far_path, 'rb') as f:
        # Get file size for validation
        f.seek(0, 2)
        actual_size = f.tell()
        f.seek(0)
        
        # Read header
        header = read_far_header(f)
        
        if header['file_size'] != actual_size:
            print(f"Warning: Header size {header['file_size']} != actual size {actual_size}")
        
        print(f"FAR Archive: {far_path.name}")
        print(f"  Files: {header['files_qty']}")
        print(f"  Size: {header['file_size']} bytes")
        print()
        
        # Read all root entries first
        entries = []
        for i in range(header['files_qty']):
            entry = read_root_entry(f)
            entries.append(entry)
        
        # Extract files
        for entry in entries:
            # Apply filter if specified
            if file_filter and entry['file_type'] not in file_filter:
                continue
            
            # Get extension
            ext = FILE_TYPES.get(entry['file_type'], 'bin')
            
            # Build output path
            out_name = entry['filename']
            if not out_name.lower().endswith(f'.{ext}'):
                out_name = f"{out_name}.{ext}"
            out_path = output_dir / out_name
            
            # Seek to file data and extract
            f.seek(entry['offset'])
            data = f.read(entry['size'])
            
            if len(data) < entry['size']:
                print(f"  Warning: Could not read full data for {entry['filename']}")
                continue
            
            # Write file
            with open(out_path, 'wb') as out_f:
                out_f.write(data)
            
            extracted.append(out_path)
            print(f"  Extracted: {entry['filename']} ({entry['size']} bytes, type {ext})")
    
    return extracted


def list_far(far_path):
    """List contents of a FAR archive without extracting."""
    far_path = Path(far_path)
    
    with open(far_path, 'rb') as f:
        # Get file size
        f.seek(0, 2)
        actual_size = f.tell()
        f.seek(0)
        
        # Read header
        header = read_far_header(f)
        
        print(f"FAR Archive: {far_path.name}")
        print(f"  Version: {header['file_ver']}")
        print(f"  Files: {header['files_qty']}")
        print(f"  Size: {header['file_size']} bytes")
        print()
        print("Contents:")
        print("-" * 60)
        
        # Read and display entries
        for i in range(header['files_qty']):
            entry = read_root_entry(f)
            ext = FILE_TYPES.get(entry['file_type'], 'bin')
            print(f"  {entry['filename']:<40} {entry['size']:>8} bytes  [{ext}]")


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        print("Examples:")
        print("  python far_extract.py game.far extracted/")
        print("  python far_extract.py textures.far -l  (list only)")
        sys.exit(1)
    
    far_path = sys.argv[1]
    
    # Check for list mode
    if len(sys.argv) > 2 and sys.argv[2] == '-l':
        list_far(far_path)
        return
    
    # Extract mode
    output_dir = sys.argv[2] if len(sys.argv) > 2 else f"{Path(far_path).stem}_extracted"
    
    # Extract TGA files only by default
    extracted = extract_far(far_path, output_dir, file_filter=[FAR_FMT_TGA])
    
    print()
    print(f"Extracted {len(extracted)} files to {output_dir}/")


if __name__ == '__main__':
    main()
