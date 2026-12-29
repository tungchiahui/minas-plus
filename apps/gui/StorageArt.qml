import QtQuick
import QtQuick.Shapes

// 以 384 × 192 的逻辑画布绘制，随窗口等比缩放。
Item {
    id: art
    implicitWidth: 384
    implicitHeight: 192

    component LayerPath: ShapePath {
        strokeWidth: -1
    }

    Shape {
        width: art.implicitWidth
        height: art.implicitHeight
        scale: art.width / width
        transformOrigin: Item.TopLeft
        antialiasing: true

        LayerPath {
            fillGradient: LinearGradient {
                y1: 6; y2: 174
                GradientStop { position: 0; color: "#dfecff" }
                GradientStop { position: 1; color: "#f5f9ff" }
            }
            PathSvg { path: `M75 121 C75 -27 309 -27 309 121 V174 H75 Z` }
        }
        LayerPath {
            fillColor: "#d6e6ff"
            PathSvg { path: `M60 155 a132 18 0 1 0 264 0 a132 18 0 1 0 -264 0` }
        }
        LayerPath {
            fillColor: "#b6d1ff"
            PathSvg { path: `M114 155 a78 10 0 1 0 156 0 a78 10 0 1 0 -156 0` }
        }
        LayerPath {
            fillColor: "#78adff"
            PathSvg { path: `M96 29 q1 9 10 10 q-9 1 -10 10 q-1 -9 -10 -10 q9 -1 10 -10
                             M312 62 q1 6 7 7 q-6 1 -7 7 q-1 -6 -7 -7 q6 -1 7 -7
                             M43 115 a3 3 0 1 0 6 0 a3 3 0 1 0 -6 0` }
        }

        // 机身与双盘位。
        LayerPath {
            fillColor: "#2554b3"
            PathSvg { path: `M137 146 h24 v9 q0 4 -4 4 h-16 q-4 0 -4 -4 Z
                             M223 146 h24 v9 q0 4 -4 4 h-16 q-4 0 -4 -4 Z` }
        }
        LayerPath {
            fillGradient: LinearGradient {
                x1: 136; y1: 37; x2: 245; y2: 118
                GradientStop { position: 0; color: "#a4d4ff" }
                GradientStop { position: 1; color: "#377beb" }
            }
            PathSvg { path: `M118 91 Q118 85 123 78 L145 46 Q149 40 158 40 H226
                             Q235 40 239 46 L261 78 Q266 85 266 91 Z` }
        }
        LayerPath {
            fillGradient: LinearGradient {
                y1: 74; y2: 154
                GradientStop { position: 0; color: "#519bff" }
                GradientStop { position: 1; color: "#1756db" }
            }
            PathSvg { path: `M136 73 H248 Q266 73 266 91 V135 Q266 153 248 153
                             H136 Q118 153 118 135 V91 Q118 73 136 73` }
        }
        LayerPath {
            fillColor: "#f5fbff"
            PathSvg { path: `M143 87 h98 a10 10 0 0 1 0 20 h-98 a10 10 0 0 1 0 -20
                             M143 118 h98 a10 10 0 0 1 0 20 h-98 a10 10 0 0 1 0 -20` }
        }
        LayerPath {
            fillColor: "#78acfb"
            PathSvg { path: `M147 95 h50 a2 2 0 0 1 0 4 h-50 a2 2 0 0 1 0 -4
                             M147 126 h50 a2 2 0 0 1 0 4 h-50 a2 2 0 0 1 0 -4` }
        }
        LayerPath {
            fillColor: "#2475ea"
            PathSvg { path: `M232 97 a4 4 0 1 0 8 0 a4 4 0 1 0 -8 0
                             M232 128 a4 4 0 1 0 8 0 a4 4 0 1 0 -8 0` }
        }

        // 云朵和文件夹仅作装饰。
        LayerPath {
            fillColor: "white"
            strokeWidth: 2
            strokeColor: "#bdd9ff"
            PathSvg { path: `M53 98 a13 13 0 0 1 -1 -26 a21 21 0 0 1 41 2
                             a12 12 0 0 1 0 24 Z` }
        }
        LayerPath {
            fillColor: "#efa52b"
            PathSvg { path: `M282 95 q0 -6 6 -6 h14 l7 7 h23 q6 0 6 6 v26 h-56 Z` }
        }
        LayerPath {
            fillColor: "white"
            PathSvg { path: `M287 100 h46 v22 h-46 Z` }
        }
        LayerPath {
            fillGradient: LinearGradient {
                y1: 104; y2: 137
                GradientStop { position: 0; color: "#ffe397" }
                GradientStop { position: 1; color: "#ffbc46" }
            }
            PathSvg { path: `M279 110 q-1 -6 5 -6 h52 q6 0 5 6 l-3 21 q-1 6 -7 6
                             h-42 q-6 0 -7 -6 Z` }
        }
    }
}
