#version 120

uniform sampler2D worldTex;
uniform vec2 panelOffset;    // pixel offset of panel top-left
uniform vec2 cellSize;       // pixel size of each cell (CELL_PX_W, CELL_PX_H)
uniform vec2 worldSize;      // world dimensions in cells (cols, rows)
uniform float windowHeight;  // window height in pixels

void main() {
    // gl_FragCoord: origin bottom-left → convert to top-left
    vec2 screenPos = vec2(gl_FragCoord.x, windowHeight - gl_FragCoord.y);

    // Relative to panel
    vec2 panelPos = screenPos - panelOffset;

    // Bounds check
    if (panelPos.x < 0.0 || panelPos.y < 0.0 ||
        panelPos.x >= worldSize.x * cellSize.x ||
        panelPos.y >= worldSize.y * cellSize.y) {
        gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    // Cell index (nearest-neighbor)
    vec2 cellIdx = floor(panelPos / cellSize);

    // Sample center of texel
    vec2 uv = (cellIdx + 0.5) / worldSize;

    gl_FragColor = texture2D(worldTex, uv);
}
