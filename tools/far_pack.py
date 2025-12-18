#!/usr/bin/env python3
"""
FAR Archive Packing Tool for Cytadela
Packs TGA textures into .far archives (reverse of far_extract.py).

FAR Format (based on farread.cpp):
- Header (20 bytes): fileId(2), fileVer(2), fileSize(4), filesQuantity(4), reserved(8)
- Root entries (20 bytes each): offset(4), size(4), type(2), nameLen(2), reserved(8)
- File names follow each entry (nameLen bytes)
- File data at specified offsets

Usage: python far_pack.py <input_dir> <output.far> [--preserve-order original.far]
"""

import struct
import os
import sys
from pathlib import Path

# FAR format constants
FAR_FILE_ID = 0x141
FAR_FILE_VER = 100

# File types by extension
FILE_TYPES = {
    '.tga': 3,   # FAR_FMT_TGA
    '.wav': 10,  # FAR_FMT_WAV
    '.mp3': 11,  # FAR_FMT_MP3
}


def get_file_type(filename):
    """Get FAR file type ID from filename extension."""
    ext = Path(filename).suffix.lower()
    return FILE_TYPES.get(ext, 3)  # Default to TGA


def read_original_order(far_path):
    """
    Read the file order from an existing FAR archive.
    Returns list of filenames in original order.
    """
    from far_extract import read_far_header, read_root_entry
    
    entries = []
    with open(far_path, 'rb') as f:
        header = read_far_header(f)
        for _ in range(header['files_qty']):
            entry = read_root_entry(f)
            entries.append(entry['filename'])
    return entries


def pack_far(input_dir, output_path, preserve_order_from=None):
    """
    Pack files from input directory into a FAR archive.
    
    Args:
        input_dir: Directory containing files to pack
        output_path: Output .far file path
        preserve_order_from: Optional path to original FAR to preserve file order
    
    Returns:
        Number of files packed
    """
    input_dir = Path(input_dir)
    output_path = Path(output_path)
    
    # Find all packable files
    files_to_pack = []
    for ext in FILE_TYPES.keys():
        files_to_pack.extend(input_dir.glob(f"*{ext}"))
        files_to_pack.extend(input_dir.glob(f"*{ext.upper()}"))
    
    # Remove duplicates (case-insensitive matching on case-sensitive fs)
    seen = set()
    unique_files = []
    for f in files_to_pack:
        name_lower = f.name.lower()
        if name_lower not in seen:
            seen.add(name_lower)
            unique_files.append(f)
    files_to_pack = unique_files
    
    if not files_to_pack:
        print(f"No packable files found in {input_dir}")
        return 0
    
    # Optionally preserve order from original archive
    if preserve_order_from:
        try:
            original_order = read_original_order(preserve_order_from)
            # Sort files by their position in original order
            order_map = {name.lower(): i for i, name in enumerate(original_order)}
            files_to_pack.sort(key=lambda f: order_map.get(f.name.lower(), 999999))
        except Exception as e:
            print(f"Warning: Could not read order from {preserve_order_from}: {e}")
    
    print(f"Packing {len(files_to_pack)} files into {output_path.name}")
    
    # Calculate file layout
    # Header (20 bytes) + entries (20 bytes each) + filenames + data
    header_size = 20
    entries_start = header_size
    
    # Calculate entry table size and filename positions
    current_pos = entries_start
    entry_info = []
    
    for file_path in files_to_pack:
        filename = file_path.name
        file_size = file_path.stat().st_size
        file_type = get_file_type(filename)
        
        # Entry is 20 bytes, followed by filename
        entry_info.append({
            'path': file_path,
            'filename': filename,
            'size': file_size,
            'type': file_type,
            'name_len': len(filename),
        })
        current_pos += 20 + len(filename)
    
    # Now we know where data section starts
    data_start = current_pos
    
    # Calculate data offsets
    current_data_offset = data_start
    for info in entry_info:
        info['offset'] = current_data_offset
        current_data_offset += info['size']
    
    total_size = current_data_offset
    
    # Write the FAR archive
    with open(output_path, 'wb') as f:
        # Write header
        header = struct.pack('<HHIiII',
            FAR_FILE_ID,      # fileId
            FAR_FILE_VER,     # fileVer
            total_size,       # fileSize
            len(entry_info),  # filesQuantity
            0,                # reserved1
            0                 # reserved2
        )
        f.write(header)
        
        # Write entries and filenames
        for info in entry_info:
            entry = struct.pack('<IIHH II',
                info['offset'],     # packedFileOffset
                info['size'],       # packedFileSize
                info['type'],       # fileType
                info['name_len'],   # fileNameLength
                0,                  # reserved1
                0                   # reserved2
            )
            f.write(entry)
            f.write(info['filename'].encode('latin-1'))
        
        # Write file data
        for info in entry_info:
            with open(info['path'], 'rb') as data_file:
                data = data_file.read()
                if len(data) != info['size']:
                    print(f"Warning: Size mismatch for {info['filename']}")
                f.write(data)
            print(f"  Packed: {info['filename']} ({info['size']} bytes)")
    
    print()
    print(f"Created: {output_path} ({total_size} bytes)")
    return len(entry_info)


def validate_far(far_path):
    """Validate a FAR archive by reading its header and entries."""
    from far_extract import read_far_header, read_root_entry
    
    far_path = Path(far_path)
    
    with open(far_path, 'rb') as f:
        # Get actual size
        f.seek(0, 2)
        actual_size = f.tell()
        f.seek(0)
        
        header = read_far_header(f)
        
        if header['file_size'] != actual_size:
            print(f"Warning: Header size {header['file_size']} != actual {actual_size}")
            return False
        
        print(f"Valid FAR archive: {far_path.name}")
        print(f"  Files: {header['files_qty']}")
        print(f"  Size: {header['file_size']} bytes")
        
        # Try reading all entries
        for i in range(header['files_qty']):
            entry = read_root_entry(f)
            if entry['offset'] + entry['size'] > actual_size:
                print(f"Error: Entry {entry['filename']} extends beyond file")
                return False
        
        return True


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        print("\nExamples:")
        print("  python far_pack.py upscaled_textures/ Gfx_hd.far")
        print("  python far_pack.py upscaled/ Gfx_hd.far --preserve-order Gfx.far")
        print("  python far_pack.py output.far --validate")
        sys.exit(1)
    
    # Check for validation mode
    if sys.argv[2] == '--validate':
        validate_far(sys.argv[1])
        return
    
    input_dir = sys.argv[1]
    output_path = sys.argv[2]
    
    preserve_from = None
    if len(sys.argv) > 4 and sys.argv[3] == '--preserve-order':
        preserve_from = sys.argv[4]
    
    pack_far(input_dir, output_path, preserve_from)


if __name__ == '__main__':
    main()
