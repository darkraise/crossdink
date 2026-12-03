# Sourced by every tools/dink bash script.
#
# DINK_NO_ENV=1 leaves PATH alone and keeps a DINK_ROOT and a DINK_PLATFORM
# already in the environment: tests use it to choose the root, the platform
# and the tools.

if [ "${DINK_NO_ENV:-}" != 1 ] || [ -z "${DINK_ROOT:-}" ]; then
  DINK_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel | tr -d '\r')"
fi

if [ "${DINK_NO_ENV:-}" != 1 ] || [ -z "${DINK_PLATFORM:-}" ]; then
  case "$(uname -s)" in
    MINGW* | MSYS*) DINK_PLATFORM=windows ;;
    Linux) DINK_PLATFORM=linux ;;
    *)
      echo "tools/dink: unsupported platform $(uname -s)" >&2
      return 1
      ;;
  esac
fi

DINK_MSYS2=/c/msys64

if [ "${DINK_NO_ENV:-}" != 1 ]; then
  if [ "$DINK_PLATFORM" = windows ]; then
    PATH="$(cygpath -u "$DINK_ROOT")/.venv/Scripts:$DINK_MSYS2/ucrt64/bin:$PATH"
  else
    PATH="$DINK_ROOT/.venv/bin:$PATH"
  fi
fi

export DINK_ROOT DINK_PLATFORM PATH

# Every pio call goes through here. On Windows the exclusion turns off Git
# Bash's path conversion for every argument, so a path argument must already
# be in cygpath -m form.
dink_pio() {
  if [ "$DINK_PLATFORM" = windows ]; then
    MSYS2_ARG_CONV_EXCL='*' python "$DINK_ROOT/tools/dink/pio_launch.py" "$@"
  else
    pio "$@"
  fi
}
