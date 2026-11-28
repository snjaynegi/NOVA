import os
import math
from PIL import Image, ImageDraw, ImageFilter

def create_modern_icon(size=256):
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    
    pad = size * 0.08
    w, h = size, size
    
    # Outer rounded squircle base with sleek gradient
    bg_mask = Image.new("L", (size, size), 0)
    bg_mask_draw = ImageDraw.Draw(bg_mask)
    bg_radius = int(size * 0.24)
    bg_mask_draw.rounded_rectangle([pad, pad, w - pad, h - pad], radius=bg_radius, fill=255)
    
    # Gradient background: deep dark obsidian/violet gradient #08060d to #151022
    bg = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    for y in range(size):
        ratio = y / float(size)
        r = int(8 * (1 - ratio) + 21 * ratio)
        g = int(6 * (1 - ratio) + 16 * ratio)
        b = int(13 * (1 - ratio) + 36 * ratio)
        line = Image.new("RGBA", (size, 1), (r, g, b, 255))
        bg.paste(line, (0, y))
    
    bg.putalpha(bg_mask)
    img.alpha_composite(bg)
    
    # Glowing subtle orchid border
    glow_border = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    gb_draw = ImageDraw.Draw(glow_border)
    gb_draw.rounded_rectangle(
        [pad, pad, w - pad, h - pad],
        radius=bg_radius,
        outline=(217, 70, 239, 180),
        width=int(max(1, size * 0.02))
    )
    img.alpha_composite(glow_border)
    
    # Central "V" Logo with neural/super-res facets
    center_x = size / 2.0
    center_y = size / 2.0
    
    # Royal Violet to Hyper Orchid gradient for V
    v_layer = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    v_draw = ImageDraw.Draw(v_layer)
    
    left_top_outer = (center_x - size * 0.28, center_y - size * 0.22)
    left_top_inner = (center_x - size * 0.12, center_y - size * 0.22)
    bottom_center = (center_x, center_y + size * 0.26)
    
    right_top_inner = (center_x + size * 0.12, center_y - size * 0.22)
    right_top_outer = (center_x + size * 0.28, center_y - size * 0.22)
    
    center_inner_notch = (center_x, center_y + size * 0.02)
    
    poly_left = [
        left_top_outer,
        left_top_inner,
        center_inner_notch,
        bottom_center
    ]
    
    poly_right = [
        right_top_inner,
        right_top_outer,
        bottom_center,
        center_inner_notch
    ]
    
    # Draw left wing: Royal Violet #8b5cf6
    v_draw.polygon(poly_left, fill=(139, 92, 246, 245))
    
    # Draw right wing: Hyper Orchid Magenta #d946ef
    v_draw.polygon(poly_right, fill=(217, 70, 239, 245))
    
    # Middle accent shard (Upscaling chevron accent)
    shard_top = (center_x, center_y - size * 0.24)
    shard_left = (center_x - size * 0.08, center_y - size * 0.10)
    shard_right = (center_x + size * 0.08, center_y - size * 0.10)
    shard_bottom = (center_x, center_y - size * 0.02)
    v_draw.polygon([shard_top, shard_right, shard_bottom, shard_left], fill=(255, 255, 255, 240))
    
    # Add a soft orchid glow around the V
    glow = v_layer.filter(ImageFilter.GaussianBlur(radius=int(max(1, size * 0.04))))
    img.alpha_composite(glow)
    img.alpha_composite(v_layer)
    
    # Energy nodes
    node_draw = ImageDraw.Draw(img)
    dot_radius = max(2, int(size * 0.022))
    dots = [
        (int(left_top_outer[0]), int(left_top_outer[1])),
        (int(right_top_outer[0]), int(right_top_outer[1])),
        (int(bottom_center[0]), int(bottom_center[1]))
    ]
    for dx, dy in dots:
        node_draw.ellipse([dx - dot_radius, dy - dot_radius, dx + dot_radius, dy + dot_radius], fill=(255, 255, 255, 255), outline=(217, 70, 239, 255), width=2)
        
    return img

def main():
    os.makedirs("resources", exist_ok=True)
    sizes = [256, 128, 64, 48, 32, 16]
    images = [create_modern_icon(s) for s in sizes]
    
    # Save master PNG
    images[0].save("resources/app_icon.png")
    images[0].save("ui/app_icon.png")
    
    # Save Windows ICO with all sizes
    images[0].save("resources/app_icon.ico", format="ICO", sizes=[(s, s) for s in sizes])
    print("Icon updated to NOVA Iris Neural scheme successfully.")

if __name__ == "__main__":
    main()
