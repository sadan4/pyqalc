from pybind11.setup_helpers import Pybind11Extension, build_ext;
from setuptools import setup;
import os;
__version__ = "0.0.1";

sources = [
    "src/main.cpp",
];

PACKAGE_NAME = "pyqalc"

ext_modules = [
    Pybind11Extension(
        PACKAGE_NAME,
        sources,
        define_macros=[
            ("VERSION_INFO", __version__)
        ],
        extra_compile_args=["-std=c++23"],
        libraries=["qalculate", "curl"],
        depends=[os.environ["LIBQALC_PATH"]]
    ),
];

setup(
    name=PACKAGE_NAME,
    version=__version__,
    ext_modules=ext_modules,
    extras_require={"test": "pytest"},
    cmdclass={"build_ext": build_ext},
    zip_safe=False,
    python_requires=">=3.13",
)
