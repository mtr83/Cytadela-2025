#!/usr/bin/env python3
"""
AI Texture Upscaling Tool for Cytadela using Google Cloud Vertex AI
Upscales TGA textures using Imagen 3 model with 4x upscaling.

Requirements:
- Google Cloud SDK installed and authenticated
- vertexai Python package: pip install google-cloud-aiplatform
- PIL/Pillow for image conversion: pip install Pillow

Usage:
    python upscale_batch.py <input_dir> <output_dir> [--scale 4] [--project PROJECT_ID]
    
Environment:
    GOOGLE_CLOUD_PROJECT - GCP project ID (or use --project flag)
"""

import os
import sys
import argparse
import base64
from pathlib import Path
from io import BytesIO

try:
    from PIL import Image
except ImportError:
    print("Error: Pillow not installed. Run: pip install Pillow")
    sys.exit(1)

# Vertex AI imports - lazy loaded to provide better error messages
vertexai = None
ImageGenerationModel = None


def init_vertex_ai(project_id, location="us-central1"):
    """Initialize Vertex AI with project and location."""
    global vertexai, ImageGenerationModel
    
    try:
        import vertexai as vai
        from vertexai.preview.vision_models import ImageGenerationModel as IGM
        vertexai = vai
        ImageGenerationModel = IGM
    except ImportError:
        print("Error: google-cloud-aiplatform not installed.")
        print("Run: pip install google-cloud-aiplatform")
        sys.exit(1)
    
    vertexai.init(project=project_id, location=location)
    return ImageGenerationModel.from_pretrained("imagegeneration@006")


def tga_to_png_bytes(tga_path):
    """Convert TGA file to PNG bytes for API upload."""
    with Image.open(tga_path) as img:
        # Convert to RGBA if necessary
        if img.mode != 'RGBA':
            img = img.convert('RGBA')
        
        buffer = BytesIO()
        img.save(buffer, format='PNG')
        return buffer.getvalue(), img.size


def png_bytes_to_tga(png_bytes, output_path, original_mode='RGBA'):
    """Convert PNG bytes back to TGA file."""
    with Image.open(BytesIO(png_bytes)) as img:
        # Match original format
        if original_mode == 'RGB':
            img = img.convert('RGB')
        elif original_mode == 'RGBA':
            img = img.convert('RGBA')
        
        img.save(output_path, format='TGA')
        return img.size


def upscale_with_vertex_ai(model, image_bytes, scale_factor=4):
    """
    Upscale image using Vertex AI Imagen.
    
    Note: Imagen doesn't have a direct "upscale" mode, so we use
    image-to-image generation with a prompt to enhance quality.
    For true upscaling, consider using external tools like RealESRGAN.
    """
    from vertexai.preview.vision_models import Image as VertexImage
    
    # Create a Vertex AI Image from bytes
    vertex_image = VertexImage(image_bytes)
    
    # Use image editing to upscale/enhance
    # Note: Imagen 3 doesn't have native upscaling, this is enhancement
    response = model.edit_image(
        base_image=vertex_image,
        prompt="Enhance and upscale this game texture, maintain pixel art style, increase detail and resolution",
        number_of_images=1,
    )
    
    if response.images:
        return response.images[0]._image_bytes
    return None


def upscale_with_local_resize(image_bytes, scale_factor=4):
    """
    Fallback: Upscale using Pillow with Lanczos resampling.
    This is a simple upscale without AI enhancement.
    """
    with Image.open(BytesIO(image_bytes)) as img:
        new_size = (img.width * scale_factor, img.height * scale_factor)
        upscaled = img.resize(new_size, Image.Resampling.LANCZOS)
        
        buffer = BytesIO()
        upscaled.save(buffer, format='PNG')
        return buffer.getvalue()


def upscale_texture(input_path, output_path, model=None, scale_factor=4, use_ai=True):
    """
    Upscale a single TGA texture.
    
    Args:
        input_path: Path to input TGA file
        output_path: Path to output TGA file
        model: Vertex AI model (or None for local upscaling)
        scale_factor: Upscaling factor (2, 4, 8)
        use_ai: If True and model available, use AI upscaling
    
    Returns:
        Tuple of (success, original_size, new_size)
    """
    try:
        # Read and convert TGA to PNG
        png_bytes, original_size = tga_to_png_bytes(input_path)
        
        # Get original image mode
        with Image.open(input_path) as img:
            original_mode = img.mode
        
        # Upscale
        if use_ai and model:
            upscaled_bytes = upscale_with_vertex_ai(model, png_bytes, scale_factor)
            if not upscaled_bytes:
                print(f"  AI upscale failed, using local fallback")
                upscaled_bytes = upscale_with_local_resize(png_bytes, scale_factor)
        else:
            upscaled_bytes = upscale_with_local_resize(png_bytes, scale_factor)
        
        # Convert back to TGA
        new_size = png_bytes_to_tga(upscaled_bytes, output_path, original_mode)
        
        return True, original_size, new_size
        
    except Exception as e:
        print(f"  Error: {e}")
        return False, None, None


def batch_upscale(input_dir, output_dir, scale_factor=4, project_id=None, use_ai=True):
    """
    Batch upscale all TGA textures in a directory.
    
    Args:
        input_dir: Directory containing TGA files
        output_dir: Output directory for upscaled TGAs
        scale_factor: Upscaling factor
        project_id: GCP project ID for Vertex AI
        use_ai: Whether to use AI upscaling
    """
    input_dir = Path(input_dir)
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    # Find all TGA files
    tga_files = list(input_dir.glob("*.tga")) + list(input_dir.glob("*.TGA"))
    
    if not tga_files:
        print(f"No TGA files found in {input_dir}")
        return
    
    print(f"Found {len(tga_files)} TGA files to upscale")
    print(f"Scale factor: {scale_factor}x")
    print(f"AI upscaling: {'enabled' if use_ai and project_id else 'disabled (local)'}")
    print()
    
    # Initialize Vertex AI if using AI upscaling
    model = None
    if use_ai and project_id:
        try:
            print("Initializing Vertex AI...")
            model = init_vertex_ai(project_id)
            print("Vertex AI initialized successfully")
        except Exception as e:
            print(f"Warning: Could not initialize Vertex AI: {e}")
            print("Falling back to local upscaling")
            model = None
    
    # Process each file
    success_count = 0
    for i, tga_file in enumerate(tga_files, 1):
        output_file = output_dir / tga_file.name
        print(f"[{i}/{len(tga_files)}] {tga_file.name}...", end=" ")
        
        success, orig_size, new_size = upscale_texture(
            tga_file, output_file, model, scale_factor, use_ai
        )
        
        if success:
            print(f"{orig_size[0]}x{orig_size[1]} -> {new_size[0]}x{new_size[1]}")
            success_count += 1
        else:
            print("FAILED")
    
    print()
    print(f"Upscaled {success_count}/{len(tga_files)} textures")
    print(f"Output: {output_dir}")


def main():
    parser = argparse.ArgumentParser(
        description="Upscale Cytadela TGA textures using AI or local algorithms"
    )
    parser.add_argument("input_dir", help="Directory containing TGA files")
    parser.add_argument("output_dir", help="Output directory for upscaled TGAs")
    parser.add_argument("--scale", type=int, default=4, choices=[2, 4, 8],
                        help="Upscaling factor (default: 4)")
    parser.add_argument("--project", default=os.environ.get("GOOGLE_CLOUD_PROJECT"),
                        help="GCP project ID for Vertex AI")
    parser.add_argument("--local", action="store_true",
                        help="Use local upscaling (Lanczos) instead of AI")
    
    args = parser.parse_args()
    
    use_ai = not args.local
    
    if use_ai and not args.project:
        print("Note: No GCP project specified (--project or GOOGLE_CLOUD_PROJECT)")
        print("Using local Lanczos upscaling instead of AI")
        use_ai = False
    
    batch_upscale(
        args.input_dir,
        args.output_dir,
        scale_factor=args.scale,
        project_id=args.project,
        use_ai=use_ai
    )


if __name__ == "__main__":
    main()
