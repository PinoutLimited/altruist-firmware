Import("env")

import hashlib
import os
import pathlib
import re
import shutil


_ARTIFACT_PREFIXES = {
    ("esp32c3", "urban"): "latest32c3",
    ("esp32c6", "urban"): "latest32c6urb",
    ("esp32c6", "insight"): "latest32c6ins",
}


def _project_option(name):
    value = env.GetProjectOption(name, "").strip().lower()
    if not value:
        raise ValueError(f"Missing required artifact metadata: {name}")
    return value


def _firmware_version_string(model, channel):
    defines = pathlib.Path(env.subst("$PROJECT_DIR")) / "defines.h"
    text = defines.read_text(encoding="utf-8")
    prefix = "R-INS_" if model == "insight" else "R-URB_"
    match = re.search(
        rf'#define SOFTWARE_VERSION_BASE "({re.escape(prefix)}[^"]+)"',
        text,
    )
    if not match:
        raise ValueError(f"SOFTWARE_VERSION_BASE for {model} not found in defines.h")
    version = match.group(1)
    if channel == "testing":
        commit = os.getenv("ALTRUIST_BUILD_COMMIT", "").strip()
        commit_short = commit[:7] if re.fullmatch(r"[0-9a-fA-F]{7,40}", commit) else ""
        if commit_short:
            version = f"{version}-testing+{commit_short}"
        else:
            version = f"{version}-testing"
    return version


def _write_artifact(source_path, output_dir, file_name, digest, version):
    output_path = output_dir / file_name
    shutil.copy2(source_path, output_path)
    output_path.with_suffix(output_path.suffix + ".md5").write_text(
        f"{digest}\n",
        encoding="ascii",
    )
    version_name = (
        file_name[:-4] + ".version" if file_name.endswith(".bin") else file_name + ".version"
    )
    (output_dir / version_name).write_text(f"{version}\n", encoding="ascii")


def _partition_size(value):
    value = value.strip().lower()
    for suffix, factor in (("k", 1024), ("m", 1024 * 1024)):
        if value.endswith(suffix):
            return int(value[:-1], 0) * factor
    return int(value, 0)


def _check_image_fits(image_path):
    # PlatformIO's own "Flash: N%" adds up a fixed list of ELF sections and misses .eh_frame,
    # so it stayed green for a C3 image larger than its slot. Compare the real file instead.
    table = pathlib.Path(env.subst("$PROJECT_DIR")) / env.GetProjectOption("board_build.partitions")
    rows = [
        [cell.strip() for cell in line.split(",")]
        for line in table.read_text(encoding="utf-8").splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]
    slot = min(_partition_size(row[4]) for row in rows if row[1] == "app")
    size = image_path.stat().st_size
    print(f"Image size: {size} of {slot} bytes ({size / slot:.1%}), {slot - size} free")
    if size > slot:
        raise RuntimeError(
            f"{image_path.name} is {size - slot} bytes larger than the app slot in {table.name}: "
            "OTA would refuse it"
        )


# Touch html-content.h so PlatformIO recompiles files that include it.
# This keeps __DATE__ fresh instead of stale from cached object files.
pathlib.Path(os.path.join(env.subst("$PROJECT_DIR"), "webserver", "html-content.h")).touch()


def after_build(source, target, env):
    _check_image_fits(pathlib.Path(target[0].path))
    environment_name = env.subst("$PIOENV")
    publish_artifacts = _project_option("custom_publish_artifacts")
    if publish_artifacts == "no":
        print(
            "Program has been built; publishable artifacts are disabled:",
            environment_name,
        )
        return
    if publish_artifacts != "yes":
        raise ValueError(
            "custom_publish_artifacts must be either 'yes' or 'no', "
            f"got {publish_artifacts!r}"
        )

    esp_target = _project_option("custom_esp_target")
    model = _project_option("custom_model")
    language = _project_option("custom_language")
    try:
        artifact_prefix = _ARTIFACT_PREFIXES[(esp_target, model)]
    except KeyError as exc:
        raise ValueError(
            f"Unsupported artifact target/model: {esp_target}/{model}"
        ) from exc

    channel = env.get("ALTRUIST_ARTIFACT_CHANNEL", "stable")
    if channel not in {"stable", "testing"}:
        raise ValueError(f"Unsupported artifact channel: {channel!r}")

    source_path = pathlib.Path(target[0].path)
    output_dir = pathlib.Path(env.subst("$PROJECT_BUILD_DIR"))
    output_dir.mkdir(parents=True, exist_ok=True)
    with source_path.open("rb") as source_file:
        digest = hashlib.file_digest(source_file, "md5").hexdigest()

    version = _firmware_version_string(model, channel)
    channel_suffix = "_testing" if channel == "testing" else ""
    artifact_name = f"{artifact_prefix}_{language}{channel_suffix}.bin"
    _write_artifact(source_path, output_dir, artifact_name, digest, version)

    compatibility_names = []
    if channel == "testing":
        compatibility_names.append(f"{artifact_prefix}_{language}_dev.bin")

    for compatibility_name in compatibility_names:
        _write_artifact(source_path, output_dir, compatibility_name, digest, version)

    print(
        "Published firmware artifact:",
        artifact_name,
        f"({channel}, {esp_target}/{model}, {language}, {version})",
    )


env.AddPostAction("$BUILD_DIR/firmware.bin", after_build)
