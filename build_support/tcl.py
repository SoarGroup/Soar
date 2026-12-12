from dataclasses import dataclass
from pathlib import Path
import os
import re
import subprocess
import sys
from typing import Optional

NO_TCL_MSG = "Tcl cannot be built: no Tcl found"


@dataclass
class TclInstallInfo:
    home: Path
    lib_dir: Path
    include_dir: Path
    # the name of the library file
    dyn_lib_name: str
    # The name of the library to use in -l... directives
    include_lib_name: str
    using_framework: bool = False

    def is_valid(self):
        if not self.lib_dir.exists():
            return False, f'lib dir does not exist: "{self.lib_dir}"'
        if not (self.lib_dir / self.dyn_lib_name).exists():
            return (
                False,
                f'lib dir does not contain {self.dyn_lib_name}: "{self.lib_dir}"',
            )
        if not self.include_dir.exists():
            return False, f'include dir does not exist: "{self.include_dir}"'
        if not (self.include_dir / "tcl.h").exists():
            return False, f'include dir does not contain tcl.h: "{self.include_dir}"'
        return True, ""


def __probe_tcl_candidates(home_dir: Path, lib_pairs: list, include_rel_dirs: list, env, label: str) -> Optional[TclInstallInfo]:
    last_msg = "no matching Tcl library/header layout"
    for inc_rel in include_rel_dirs:
        inc_dir = home_dir / inc_rel
        for dyn_name, inc_lib in lib_pairs:
            info = TclInstallInfo(
                home=home_dir,
                lib_dir=home_dir / "lib",
                include_dir=inc_dir,
                dyn_lib_name=dyn_name,
                include_lib_name=inc_lib,
            )
            valid, msg = info.is_valid()
            if valid:
                return info
            last_msg = msg
    print(f"{env['INDENT']}Tcl not found in {label}: {last_msg}")
    return None


def __discover_mac_lib_pairs(lib_dir: Path, suffixes: list) -> list:
    pairs = []
    seen = set()
    if lib_dir.is_dir():
        matches = []
        for p in lib_dir.glob("libtcl*.dylib"):
            if "stub" in p.name:
                continue
            m = re.match(r"^libtcl(\d+)\.(\d+)(.*)\.dylib$", p.name)
            if m and m.group(3) in suffixes:
                ver = (int(m.group(1)), int(m.group(2)))
                suf = m.group(3)
                matches.append((ver, suffixes.index(suf), p.name, f"tcl{ver[0]}.{ver[1]}{suf}"))
        matches.sort(key=lambda item: (-item[0][0], -item[0][1], item[1]))
        for _, _, dyn_name, inc_lib in matches:
            if (dyn_name, inc_lib) not in seen:
                seen.add((dyn_name, inc_lib))
                pairs.append((dyn_name, inc_lib))
    for ver_str in ("9.1", "9.0", "8.6"):
        for s in suffixes:
            pair = (f"libtcl{ver_str}{s}.dylib", f"tcl{ver_str}{s}")
            if pair not in seen:
                seen.add(pair)
                pairs.append(pair)
    return pairs


def __get_tcl_from_local_dir_mac(env, local_compiled_dir=None, tcl_suffix=None) -> Optional[TclInstallInfo]:
    if not local_compiled_dir:
        return None

    home_dir = Path(local_compiled_dir)
    suffixes = [tcl_suffix] if tcl_suffix is not None else [""]
    pairs = __discover_mac_lib_pairs(home_dir / "lib", suffixes)
    return __probe_tcl_candidates(
        home_dir, pairs, ["include/tcl-tk", "include"], env, str(local_compiled_dir)
    )


def __get_brew_tcl_install_info_mac(env) -> Optional[TclInstallInfo]:
    # Prefer non-deprecated Homebrew `tcl-tk` (Tcl 9.x), falling back to `tcl-tk@8` (Tcl 8.6) if installed.
    prefix_candidates = ["tcl-tk", "tcl-tk@8"]

    for prefix in prefix_candidates:
        print(f"{env['INDENT']}Checking brew prefix {prefix}...")
        try:
            brew_installed_dir = (
                subprocess.check_output(["brew", "--prefix", prefix], stderr=subprocess.DEVNULL).decode().strip()
            )
        except (subprocess.CalledProcessError, FileNotFoundError):
            print(f"{env['INDENT']}Could not locate Tcl at brew prefix {prefix}")
            continue

        home_dir = Path(brew_installed_dir)
        info = __probe_tcl_candidates(
            home_dir,
            __discover_mac_lib_pairs(home_dir / "lib", [""]),
            ["include/tcl-tk", "include"],
            env,
            f"brew prefix {prefix} ({home_dir})",
        )
        if info:
            return info

    return None


def __get_system_tcl_install_info_mac(env) -> Optional[TclInstallInfo]:
    tcl_home = Path("/Library/Frameworks/Tcl.framework/Versions/Current")
    install_info = TclInstallInfo(
        home=tcl_home,
        lib_dir=tcl_home,
        include_dir=tcl_home / "Headers",
        dyn_lib_name="Tcl",
        include_lib_name="Tcl",
        using_framework=True,
    )
    valid, msg = install_info.is_valid()
    if not valid:
        print(f"{env['INDENT']}System Tcl not found: {msg}")
        return None
    return install_info


def __prepare_for_compiling_with_tcl_mac(env, tcl_path_override, tcl_suffix):
    install_info = __get_tcl_from_local_dir_mac(env, tcl_path_override, tcl_suffix) or \
        __get_brew_tcl_install_info_mac(env) or \
        __get_system_tcl_install_info_mac(env)
    if not install_info:
        return False

    print(f"{env['INDENT']}Found Tcl: " + str(install_info.home))

    __append_tcl_compile_flags(env, install_info)
    if install_info.using_framework:
        env.Append(LINKFLAGS=["-framework", install_info.dyn_lib_name])
    else:
        env.Append(LIBS=[install_info.dyn_lib_name])

    # Link error occurs if we include the -bundle flag with -flat_namespace, so we removed it
    env.Append(SHLINKFLAGS=env.Split('$LINKFLAGS -flat_namespace -undefined suppress -fmessage-length=0'))

    return True


def __prepare_for_compiling_with_tcl_linux(env, tcl_path_override, tcl_suffix):
    indent = env["INDENT"]

    if tcl_path_override:
        home_dir = Path(tcl_path_override)
        suffixes = [tcl_suffix] if tcl_suffix is not None else ["t", ""]
        pairs = []
        for s in suffixes:
            pairs.extend([
                (f"libtcl8.6{s}.so", f"tcl8.6{s}"),
                (f"tcl86{s}.so", f"tcl86{s}"),
                (f"libtcl9.1{s}.so", f"tcl9.1{s}"),
                (f"tcl91{s}.so", f"tcl91{s}"),
                (f"libtcl9.0{s}.so", f"tcl9.0{s}"),
                (f"tcl90{s}.so", f"tcl90{s}"),
            ])
        install_info = __probe_tcl_candidates(home_dir, pairs, ["include", "include/tcl8.6", "include/tcl9.1", "include/tcl9.0"], env, str(home_dir))
        if not install_info:
            return False
        print(f"{indent}Found Tcl at specified location: " + str(install_info.home))
        __append_tcl_compile_flags(env, install_info)
    else:
        try:
            env.ParseConfig("pkg-config tcl --libs --cflags")
        except OSError:
            print(
                f"{indent}pkg-config didn't find tcl package; try `apt-get install tcl-dev`"
            )
            return False
        print(f"{indent}Found Tcl with pkg-config")

    return True


def __prepare_for_compiling_with_tcl_windows(env, tcl_path_override, tcl_suffix):
    indent = env["INDENT"]

    if tcl_path_override:
        home_dir = Path(tcl_path_override)
    else:
        home_dir = Path("C:/ActiveTcl")

    suffixes = [tcl_suffix] if tcl_suffix is not None else ["t", ""]
    # Also try empty suffix automatically when Tcl 9.0 (which dropped the 't' suffix) is installed
    if "" not in suffixes:
        suffixes.append("")
    pairs = []
    for s in suffixes:
        pairs.extend([
            (f"tcl86{s}.lib", f"tcl86{s}"),
            (f"tcl91{s}.lib", f"tcl91{s}"),
            (f"tcl90{s}.lib", f"tcl90{s}"),
        ])
    install_info = __probe_tcl_candidates(home_dir, pairs, ["include"], env, str(home_dir))
    if not install_info:
        print(f"{indent}{NO_TCL_MSG}")
        return False
    print(f"{indent}Found Tcl: " + str(install_info.home))

    __append_tcl_compile_flags(env, install_info)
    # Windows DLLs need to get linked to dependencies, whereas Linux and Mac shared objects do not
    # (not sure if this is really needed for TclSoarLib)
    env.Append(LIBS=[install_info.include_lib_name])

    return True


def __append_tcl_compile_flags(env, install_info: TclInstallInfo):
    env.Append(CXXFLAGS=["-I" + str(install_info.include_dir.absolute())])
    env.Append(CPPPATH=[str(install_info.include_dir.absolute())])
    env.Append(LIBPATH=[install_info.lib_dir.absolute()])


# TODO: a more ideal solution would figure out the suffix for you by examining the files in
# the Tcl directory. That's a lot of work for not many users right now; plus, Tcl 8.7 won't
# even have a suffix anymore.
def prepare_for_compiling_with_tcl(env, tcl_path_override=None, tcl_suffix=None):
    """Find the Tcl library and add the necessary compiler/linker flags to env.
    Return True if successful, False otherwise.
    tcl_path_override: If specified, this path will be searched first for a Tcl installation.
    tcl_suffix: If specified, the suffix will be expected on Tcl binary names. Tcl 8.6 uses
    "t" on Linux and Windows and "" on Mac by default. The suffix is supposed to indicate the
    type of the Tcl build, but can be overridden by the user when building Tcl.
    """

    indent = env["INDENT"]

    print("Looking for Tcl...")
    if tcl_path_override:
        print(f"{indent}Tcl path override specified: {tcl_path_override}")
        if not Path(tcl_path_override).exists():
            raise FileNotFoundError(
                f"Specified Tcl path does not exist: {tcl_path_override}"
            )

    if sys.platform == "darwin":
        if not __prepare_for_compiling_with_tcl_mac(env, tcl_path_override, tcl_suffix):
            print(f"{indent}{NO_TCL_MSG}")
            return False

    elif sys.platform.startswith("linux"):
        if not __prepare_for_compiling_with_tcl_linux(env, tcl_path_override, tcl_suffix):
            print(f"{indent}{NO_TCL_MSG}")
            return False

    elif sys.platform == "win32":
        if not __prepare_for_compiling_with_tcl_windows(env, tcl_path_override, tcl_suffix):
            print(f"{indent}{NO_TCL_MSG}")
            return False

    if os.name == "posix":
        # -fPic is needed to make the code position independent, which is necessary for Tcl.
        env.Append(CPPFLAGS=["-fPIC"])

    return True
