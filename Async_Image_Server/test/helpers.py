import os
import socket
import cv2
import numpy as np


def serialize_image(img: np.array) -> bytes:
    success, encoded_image = cv2.imencode(".png", img)
    if not success:
        raise ValueError("Failed to encode image")
    return encoded_image.tobytes()


def deserialize_image(img_data: bytes) -> bytes:
    img = np.frombuffer(img_data, np.uint8)
    return cv2.imdecode(img, cv2.IMREAD_UNCHANGED)


def create_test_image(width: int, height: int, color: tuple = (255, 0, 0)) -> tuple:
    img = np.zeros((height, width, 3), dtype=np.uint8)
    img[:] = color
    img_name = os.environ.get('PYTEST_CURRENT_TEST').split(':')[-1].split(' ')[0]
    return img, img_name


def add_watermark(img, dx: int, dy: int, text: str):
    font_face = cv2.FONT_HERSHEY_SIMPLEX
    font_scale = 1.0
    thickness = 2
    text_size, baseline = cv2.getTextSize(text, font_face, font_scale, thickness)
    height, width = img.shape[:2]
    x = height - text_size[0] - dx
    y = width - text_size[1] - dy
    cv2.putText(img, text, (x, y), font_face, font_scale, (255, 255, 255), thickness, cv2.LINE_8)


def compare_images(ref_img: str, res_img: str, diff_img: str) -> bool:
    ref_img_data = cv2.imread(ref_img, 0)
    res_img_data = cv2.imread(res_img, 0)
    diff_img_data = cv2.absdiff(ref_img_data, res_img_data)
    cv2.imwrite(diff_img, diff_img_data)
    return diff_img_data.any()


def send_request(host: str, port: int, request: bytes, timeout: int) -> bytes:
    with socket.create_connection((host, port), timeout=timeout) as sock:
        sock.sendall(request)
        response = b""
        while True:
            chunk = sock.recv(4096)
            if not chunk:
                break
            response += chunk
        return response
