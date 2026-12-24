import asyncio
import base64
import ctypes
import io
import flet as ft
from PIL import Image

WIDTH, HEIGHT = 320, 240

gd = ctypes.CDLL("libgoddard.so")
gd.gd_bridge_init.argtypes = [ctypes.c_int, ctypes.c_int]
gd.gd_bridge_touch.argtypes = [
    ctypes.c_float, ctypes.c_float,
    ctypes.c_int, ctypes.c_int, ctypes.c_int,
]
gd.gd_bridge_get_framebuffer.restype = ctypes.POINTER(ctypes.c_uint8)
gd.gd_bridge_init(WIDTH, HEIGHT)

async def main(page: ft.Page):
    page.title = "SM64 Mario Head"
    page.bgcolor = ft.Colors.BLACK
    page.padding = 0

    state = {"freeze": False, "rotate": False}
    is_touching = False
    touch_x, touch_y = 0.5, 0.5

    head_img = ft.Image(
        src_base64="iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk+A8AAQUBAScY42YAAAAASUVORK5CYII=",
        width=360,
        height=270,
        fit=ft.ImageFit.CONTAIN,
        gapless_playback=True,
    )

    def update_coords(lx: float, ly: float):
        nonlocal touch_x, touch_y
        touch_x = max(0.0, min(1.0, lx / 360.0))
        touch_y = max(0.0, min(1.0, ly / 270.0))

    def on_pan_start(e: ft.DragStartEvent):
        nonlocal is_touching
        is_touching = True
        update_coords(e.local_x, e.local_y)

    def on_pan_update(e: ft.DragUpdateEvent):
        update_coords(e.local_x, e.local_y)

    def on_pan_end(e: ft.DragEndEvent):
        nonlocal is_touching
        is_touching = False

    canvas_area = ft.GestureDetector(
        content=head_img,
        on_pan_start=on_pan_start,
        on_pan_update=on_pan_update,
        on_pan_end=on_pan_end,
    )

    controls = ft.Column(
        [
            ft.Switch(
                label="Pin / Freeze Stretch (R)",
                value=False,
                on_change=lambda e: state.update(freeze=e.control.value),
            ),
            ft.Switch(
                label="Rotate Head Instead of Grab",
                value=False,
                on_change=lambda e: state.update(rotate=e.control.value),
            ),
        ],
        horizontal_alignment=ft.CrossAxisAlignment.CENTER,
    )

    page.add(
        ft.SafeArea(
            ft.Column(
                [canvas_area, controls],
                alignment=ft.MainAxisAlignment.CENTER,
                horizontal_alignment=ft.CrossAxisAlignment.CENTER,
                expand=True,
            ),
            expand=True,
        )
    )

    async def render_loop():
        while True:
            gd.gd_bridge_touch(
                touch_x, touch_y,
                int(is_touching), int(state["freeze"]), int(state["rotate"])
            )
            gd.gd_bridge_step()
            ptr = gd.gd_bridge_get_framebuffer()
            raw = ctypes.string_at(ptr, WIDTH * HEIGHT * 4)
            im = Image.frombytes("RGBA", (WIDTH, HEIGHT), raw)
            buf = io.BytesIO()
            im.save(buf, format="PNG", compress_level=1)
            head_img.src_base64 = base64.b64encode(buf.getvalue()).decode("ascii")
            head_img.update()
            await asyncio.sleep(1 / 30)

    page.run_task(render_loop)

ft.app(target=main)
