#!/usr/bin/env python3
"""
Unified Texture Upscaling Pipeline for Cytadela 2025
Extracts, upscales, and repacks .far archives in one step.

Usage:
    python upscale_textures.py <archive.far> [options]
    python upscale_textures.py --all [options]  # Process all texture archives

Options:
    --scale 4           Upscaling factor (2, 4, 8)
    --output-dir DIR    Output directory for HD textures
    --project GCP_ID    GCP project for Vertex AI (or use GOOGLE_CLOUD_PROJECT env)
    --local             Use local Lanczos upscaling instead of AI

Examples:
    python upscale_textures.py data/tex/Gfx.far --scale 4
    python upscale_textures.py --all --scale 4 --local
"""

import os
import sys
import argparse
import tempfile
import shutil
from pathlib import Path

# Add tools directory to path for imports
TOOLS_DIR = Path(__file__).parent
sys.path.insert(0, str(TOOLS_DIR))

from far_extract import extract_far
from far_pack import pack_far
from upscale_batch import batch_upscale


# Default texture archives to process
DEFAULT_ARCHIVES = [
    'Gfx.far',
    'Menu.far',
    'Centrum.far',
    'Magazyny.far',
    'Laboratoria.far',
    'Wiezienie.far',
    'Podziemia.far',
    'Elektrownia.far',
    'Hangar.far',
    'Kanaly.far',
]


def find_texture_archives(data_dir):
    """Find all .far texture archives in the data directory."""
    data_dir = Path(data_dir)
    tex_dir = data_dir / 'tex'
    
    if not tex_dir.exists():
        print(f"Error: Texture directory not found: {tex_dir}")
        return []
    
    archives = []
    for far_file in tex_dir.glob("*.far"):
        if far_file.name not in ['._*']:  # Skip macOS resource forks
            archives.append(far_file)
    
    return sorted(archives)


def upscale_archive(archive_path, output_dir, scale_factor=4, project_id=None, use_ai=True):
    """
    Upscale all textures in a .far archive.
    
    Args:
        archive_path: Path to input .far archive
        output_dir: Directory for output HD archives
        scale_factor: Upscale factor (2, 4, 8)
        project_id: GCP project ID for Vertex AI
        use_ai: Whether to use AI upscaling
    
    Returns:
        Path to the output HD archive (or None on failure)
    """
    archive_path = Path(archive_path)
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    archive_name = archive_path.stem
    print(f"\n{'='*60}")
    print(f"Processing: {archive_path.name}")
    print(f"{'='*60}")
    
    # Create temp directories
    with tempfile.TemporaryDirectory() as temp_dir:
        temp_path = Path(temp_dir)
        extract_dir = temp_path / "extracted"
        upscaled_dir = temp_path / "upscaled"
        
        # Step 1: Extract
        print(f"\n[1/3] Extracting textures...")
        try:
            extracted = extract_far(archive_path, extract_dir)
            if not extracted:
                print(f"  No textures extracted from {archive_path.name}")
                return None
            print(f"  Extracted {len(extracted)} textures")
        except Exception as e:
            print(f"  Extraction failed: {e}")
            return None
        
        # Step 2: Upscale
        print(f"\n[2/3] Upscaling textures ({scale_factor}x)...")
        try:
            batch_upscale(
                extract_dir,
                upscaled_dir,
                scale_factor=scale_factor,
                project_id=project_id,
                use_ai=use_ai
            )
        except Exception as e:
            print(f"  Upscaling failed: {e}")
            return None
        
        # Step 3: Repack
        print(f"\n[3/3] Repacking archive...")
        output_archive = output_dir / f"{archive_name}_hd.far"
        try:
            pack_far(upscaled_dir, output_archive, preserve_order_from=archive_path)
            print(f"  Created: {output_archive}")
        except Exception as e:
            print(f"  Packing failed: {e}")
            return None
    
    return output_archive


def upscale_all(data_dir, output_dir, scale_factor=4, project_id=None, use_ai=True, 
                archives=None):
    """
    Upscale multiple .far archives.
    
    Args:
        data_dir: Base data directory containing tex/
        output_dir: Output directory for HD archives
        scale_factor: Upscale factor
        project_id: GCP project ID
        use_ai: Whether to use AI
        archives: List of archive names to process (or None for defaults)
    """
    data_dir = Path(data_dir)
    tex_dir = data_dir / 'tex'
    
    if archives is None:
        archives = DEFAULT_ARCHIVES
    
    results = {'success': [], 'failed': []}
    
    for archive_name in archives:
        archive_path = tex_dir / archive_name
        if not archive_path.exists():
            print(f"\nSkipping {archive_name} (not found)")
            continue
        
        result = upscale_archive(
            archive_path, output_dir, scale_factor, project_id, use_ai
        )
        
        if result:
            results['success'].append(archive_name)
        else:
            results['failed'].append(archive_name)
    
    # Summary
    print(f"\n{'='*60}")
    print("UPSCALING COMPLETE")
    print(f"{'='*60}")
    print(f"Successful: {len(results['success'])}")
    for name in results['success']:
        print(f"  ✓ {name}")
    
    if results['failed']:
        print(f"Failed: {len(results['failed'])}")
        for name in results['failed']:
            print(f"  ✗ {name}")
    
    print(f"\nOutput directory: {output_dir}")
    return results


def main():
    parser = argparse.ArgumentParser(
        description="Upscale Cytadela texture archives"
    )
    parser.add_argument("archive", nargs="?", help="Path to .far archive (or use --all)")
    parser.add_argument("--all", action="store_true", 
                        help="Process all default texture archives")
    parser.add_argument("--archives", nargs="+", 
                        help="List of archive names to process")
    parser.add_argument("--scale", type=int, default=4, choices=[2, 4, 8],
                        help="Upscaling factor (default: 4)")
    parser.add_argument("--output-dir", default="data/tex_hd",
                        help="Output directory for HD textures")
    parser.add_argument("--data-dir", default="data",
                        help="Base data directory")
    parser.add_argument("--project", default=os.environ.get("GOOGLE_CLOUD_PROJECT"),
                        help="GCP project ID for Vertex AI")
    parser.add_argument("--local", action="store_true",
                        help="Use local upscaling instead of AI")
    
    args = parser.parse_args()
    
    use_ai = not args.local
    
    if use_ai and not args.project:
        print("Note: No GCP project specified, using local Lanczos upscaling")
        use_ai = False
    
    if args.all or args.archives:
        # Process multiple archives
        archives = args.archives if args.archives else None
        upscale_all(
            args.data_dir,
            args.output_dir,
            scale_factor=args.scale,
            project_id=args.project,
            use_ai=use_ai,
            archives=archives
        )
    elif args.archive:
        # Process single archive
        upscale_archive(
            args.archive,
            args.output_dir,
            scale_factor=args.scale,
            project_id=args.project,
            use_ai=use_ai
        )
    else:
        parser.print_help()
        print("\nExamples:")
        print("  python upscale_textures.py data/tex/Gfx.far --scale 4")
        print("  python upscale_textures.py --all --scale 4 --local")
        print("  python upscale_textures.py --archives Gfx.far Menu.far --scale 4")


if __name__ == "__main__":
    main()
