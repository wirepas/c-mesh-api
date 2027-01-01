#!/usr/bin/env python3
"""Check that the nanopb generator can run with the installed Python packages.

Print the version of protobuf, or stop with what is missing and how to install it.
"""
import os
import shutil
import sys


def find_problem():
    """Return what prevents the generator from running, None if nothing."""
    try:
        import google.protobuf
        from google.protobuf import reflection
    except ImportError as e:
        return "the protobuf package cannot be used ({})".format(e)

    if not hasattr(reflection, "MakeClass"):
        return "protobuf {} is not compatible with this version of nanopb".format(
            google.protobuf.__version__
        )

    try:
        import pkg_resources  # noqa: F401
    except ImportError as e:
        return "the setuptools package cannot be used ({})".format(e)

    try:
        import grpc_tools.protoc  # noqa: F401
    except ImportError as e:
        # The generator uses protoc of the system without grpcio-tools
        if shutil.which("protoc") is None:
            return "no protoc found, and grpcio-tools cannot be used ({})".format(e)

    print(google.protobuf.__version__)
    return None


if __name__ == "__main__":
    PROBLEM = find_problem()
    if PROBLEM is not None:
        REQUIREMENTS = os.path.join(
            os.path.dirname(os.path.abspath(__file__)), "requirements.txt"
        )
        sys.exit(
            "Cannot generate the proto code: {}.\n"
            "Install the required packages, for example in a virtual environment:\n"
            '  pip install -r "{}"\n'
            "Python used: {}".format(PROBLEM, REQUIREMENTS, sys.executable)
        )
