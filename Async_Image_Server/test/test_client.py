import time

import pytest

from concurrent.futures import ThreadPoolExecutor, as_completed
from contextlib import contextmanager
from google.protobuf.message import DecodeError

from .request_pb2 import Request, WaterMark
from .response_pb2 import Response

from .helpers import *


@contextmanager
def send(server_address: tuple, request: Request, timeout: int = 5) -> Response:
    host, port = server_address
    response_data = send_request(host, port, request.SerializeToString(), timeout)
    response = Response()
    try:
        response.ParseFromString(response_data)
    except DecodeError as e:
        raise ValueError("Failed to decode response: " + str(e))
    yield response


@pytest.fixture
def server_address() -> tuple:
    return "127.0.0.1", 8888


def test_empty(tmp_path, server_address):
    watermark = WaterMark(dx=50, dy=50, text="Watermark")

    request = Request()
    request.watermark.CopyFrom(watermark)

    with send(server_address, request) as response:
        assert len(response.images) == 0, "Server should return an empty response for an empty request"


def test_single_image(tmp_path, server_address):
    watermark = WaterMark(dx=25, dy=25, text="Watermark")
    img, img_name = create_test_image(300, 300, color=(0, 255, 0))

    request = Request()
    request.watermark.CopyFrom(watermark)
    request.images.append(serialize_image(img))

    with send(server_address, request) as response:
        assert len(response.images) == 1, "Server should return exactly one image"
        res_img = deserialize_image(response.images[0])
        assert res_img.shape == img.shape, "Result image should have the same shape as input"
        cv2.imwrite(f"{tmp_path}/result_{img_name}.png", res_img)

    compare_res = compare_images(f"data/{img_name}.png", f"{tmp_path}/result_{img_name}.png",
                                 f"{tmp_path}/diff_{img_name}.png")
    assert not compare_res, "Result image differs from reference one"


def test_single_image_long_watermark_text(tmp_path, server_address):
    watermark = WaterMark(dx=10, dy=10, text="This is a very long watermark text for testing purposes")
    img, img_name = create_test_image(300, 300, color=(0, 255, 0))

    request = Request()
    request.watermark.CopyFrom(watermark)
    request.images.append(serialize_image(img))

    with send(server_address, request) as response:
        assert len(response.images) == 1, "Server should return exactly one image"
        res_img = deserialize_image(response.images[0])
        assert res_img.shape == img.shape, "Result image should have the same shape as input"
        cv2.imwrite(f"{tmp_path}/result_{img_name}.png", res_img)

    compare_res = compare_images(f"data/{img_name}.png", f"{tmp_path}/result_{img_name}.png",
                                 f"{tmp_path}/diff_{img_name}.png")
    assert not compare_res, "Result image differs from reference one"


def test_single_image_invalid_data(server_address):
    watermark = WaterMark(dx=25, dy=25, text="Watermark")

    request = Request()
    request.watermark.CopyFrom(watermark)
    request.images.append(b"Invalid image data")

    with send(server_address, request) as response:
        assert len(response.images) == 0, "Server should return no images for invalid image data"


def test_single_image_invalid_data_watermark(tmp_path, server_address):
    img, img_name = create_test_image(300, 300, color=(0, 255, 0))

    request = Request()
    request.images.append(serialize_image(img))

    with send(server_address, request) as response:
        assert len(response.images) == 1, "Server should process the image even without a watermark"
        res_img = deserialize_image(response.images[0])
        assert res_img.shape == img.shape, "Result image should have the same shape as input"
        cv2.imwrite(f"{tmp_path}/result_{img_name}.png", res_img)

    compare_res = compare_images(f"data/{img_name}.png", f"{tmp_path}/result_{img_name}.png",
                                 f"{tmp_path}/diff_{img_name}.png")
    assert not compare_res, "Result image differs from reference one"


def test_multiple_images(tmp_path, server_address):
    watermark = WaterMark(dx=25, dy=25, text="Watermark")
    images = [
        create_test_image(100, 100, color=(255, 0, 0)),
        create_test_image(200, 200, color=(0, 255, 0)),
        create_test_image(300, 300, color=(0, 0, 255))
    ]

    request = Request()
    request.watermark.CopyFrom(watermark)
    request.images.extend([serialize_image(img) for img, img_name in images])

    with send(server_address, request) as response:
        assert len(response.images) == 3, "Server should return exactly three image"
        for image_idx, image in enumerate(response.images):
            res_img = deserialize_image(image)
            img, img_name = images[image_idx]
            assert res_img.shape == img.shape, "Result image should have the same shape as input"
            cv2.imwrite(f"{tmp_path}/result_{img_name}_{image_idx}.png", res_img)

    for image_idx, (image, image_name) in enumerate(images):
        compare_res = compare_images(f"data/{image_name}_{image_idx}.png", f"{tmp_path}/result_{image_name}_{image_idx}.png",
                                     f"{tmp_path}/diff_{image_name}_{image_idx}.png")
        assert not compare_res, "Result image differs from reference one"


@pytest.mark.timeout(5)
def test_single_image_multiple_requests(tmp_path, server_address):
    watermark = WaterMark(dx=25, dy=25, text="Watermark")
    img, img_name = create_test_image(300, 300, color=(0, 255, 0))

    request = Request()
    request.watermark.CopyFrom(watermark)
    request.images.append(serialize_image(img))

    num_requests = 2**10
    timeout = 5

    def _send_single_request():
        start_time = time.time()
        with send(server_address, request, timeout) as response:
            pass
        assert response
        elapsed_time = time.time() - start_time
        return elapsed_time, response

    with ThreadPoolExecutor(max_workers=8) as executor:
        futures = [executor.submit(_send_single_request) for _ in range(num_requests)]
        responses = []
        for future_idx, future in enumerate(as_completed(futures)):
            try:
                elapsed_time, response = future.result()
                responses.append((elapsed_time, response))

                assert len(response.images) == 1, "Server should return exactly one image per request"

                res_img = deserialize_image(response.images[0])
                assert res_img.shape == img.shape, "Result image should have the same shape as input"

                cv2.imwrite(f"{tmp_path}/result_{img_name}_{future_idx}.png", res_img)
                compare_res = compare_images(f"data/{img_name}.png", f"{tmp_path}/result_{img_name}_{future_idx}.png",
                                             f"{tmp_path}/diff_{img_name}_{future_idx}.png")
                assert not compare_res, "Result image differs from reference one"
            except TimeoutError as e:
                pytest.fail(f"Request timed out: {e}")
            except Exception as e:
                pytest.fail(f"Unexpected error: {e}")

    assert len(responses) == num_requests, "Some requests did not complete successfully"
