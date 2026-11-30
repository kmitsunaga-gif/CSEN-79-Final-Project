from pathlib import Path
import matplotlib.pyplot as plt
import pandas as pd

RESULTS_DIR = Path("results")
PLOTS_DIR = Path("plots")
PLOTS_DIR.mkdir(parents=True, exist_ok=True)


def parse_extra_kv(extra_val: object) -> dict[str, float]:
    """Parse semicolon-separated key=value pairs from the `extra` column."""
    parsed: dict[str, float] = {}
    if not isinstance(extra_val, str) or not extra_val.strip():
        return parsed
    for item in extra_val.split(";"):
        if "=" not in item:
            continue
        k, v = item.split("=", 1)
        k = k.strip()
        v = v.strip()
        try:
            parsed[k] = float(v)
        except ValueError:
            continue
    return parsed


def plot_m5_memory(csv_path: Path) -> None:
    if not csv_path.exists():
        print(f"Skipping {csv_path} (not found)")
        return

    df = pd.read_csv(csv_path)
    if df.empty:
        print(f"Skipping {csv_path} (empty)")
        return

    extra_dicts = df["extra"].apply(parse_extra_kv) if "extra" in df.columns else []
    extra_df = pd.DataFrame(list(extra_dicts))
    df = pd.concat([df.reset_index(drop=True), extra_df], axis=1)

    for metric, ylabel, filename in [
        ("bytes_per_order", "Bytes per Order", "m5_bytes_per_order.png"),
        ("live_bytes", "Live Bytes", "m5_live_bytes.png"),
    ]:
        if metric not in df.columns:
            continue

        workloads = sorted(df["workload"].dropna().unique()) if "workload" in df.columns else ["ALL"]
        fig, axes = plt.subplots(1, len(workloads), figsize=(5 * len(workloads), 4), squeeze=False)

        for idx, w in enumerate(workloads):
            ax = axes[0][idx]
            sub = df[df["workload"] == w] if "workload" in df.columns else df
            for impl, grp in sub.groupby("impl"):
                grp_sorted = grp.sort_values("n")
                ax.plot(grp_sorted["n"], grp_sorted[metric], marker="o", label=str(impl))
            ax.set_xscale("log")
            ax.set_xlabel("n (log scale)")
            ax.set_ylabel(ylabel)
            ax.set_title(f"M5 {metric} ({w})")
            ax.grid(True, which="both", linestyle="--", alpha=0.4)
            ax.legend()

        fig.tight_layout()
        out_file = PLOTS_DIR / filename
        fig.savefig(out_file, dpi=200)
        plt.close(fig)
        print(f"Saved {out_file}")


def plot_m2_replay(csv_path: Path) -> None:
    if not csv_path.exists():
        print(f"Skipping {csv_path} (not found)")
        return

    df = pd.read_csv(csv_path)
    if df.empty:
        print(f"Skipping {csv_path} (empty)")
        return

    metric = "ns_per_op" if "ns_per_op" in df.columns else "median_ns"
    workloads = sorted(df["workload"].dropna().unique()) if "workload" in df.columns else ["ALL"]
    fig, axes = plt.subplots(1, len(workloads), figsize=(5 * len(workloads), 4), squeeze=False)

    for idx, w in enumerate(workloads):
        ax = axes[0][idx]
        sub = df[df["workload"] == w] if "workload" in df.columns else df
        for impl, grp in sub.groupby("impl"):
            grp_sorted = grp.sort_values("n")
            ax.plot(grp_sorted["n"], grp_sorted[metric], marker="o", label=str(impl))
        ax.set_xscale("log")
        ax.set_xlabel("n (log scale)")
        ax.set_ylabel(metric)
        ax.set_title(f"M2 {metric} ({w})")
        ax.grid(True, which="both", linestyle="--", alpha=0.4)
        ax.legend()

    fig.tight_layout()
    out_file = PLOTS_DIR / "m2_scaling.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def plot_m1_stats(csv_path: Path) -> None:
    if not csv_path.exists():
        print(f"Skipping {csv_path} (not found)")
        return

    df = pd.read_csv(csv_path)
    if df.empty or "operation" not in df.columns:
        print(f"Skipping {csv_path} (empty or missing operation column)")
        return

    metric = "ns_per_op" if "ns_per_op" in df.columns else "median_ns"
    pivot = df.pivot_table(index="operation", columns="impl", values=metric, aggfunc="median")
    ax = pivot.plot(kind="bar", figsize=(8, 4.5))
    ax.set_ylabel(metric)
    ax.set_title("M1 Operation Comparison by Implementation")
    ax.grid(True, axis="y", linestyle="--", alpha=0.4)
    plt.xticks(rotation=30, ha="right")
    plt.tight_layout()

    out_file = PLOTS_DIR / "m1_operations.png"
    plt.savefig(out_file, dpi=200)
    plt.close()
    print(f"Saved {out_file}")


def plot_dll_bench(csv_path: Path) -> None:
    if not csv_path.exists():
        print(f"Skipping {csv_path} (not found)")
        return

    df = pd.read_csv(csv_path)
    if df.empty or "operation" not in df.columns:
        print(f"Skipping {csv_path} (empty or missing operation column)")
        return

    ops = sorted(df["operation"].dropna().unique())
    fig, axes = plt.subplots(1, len(ops), figsize=(4.5 * len(ops), 4), squeeze=False)

    for idx, op in enumerate(ops):
        ax = axes[0][idx]
        sub = df[df["operation"] == op]
        for impl, grp in sub.groupby("impl"):
            grp_sorted = grp.sort_values("n")
            ax.plot(grp_sorted["n"], grp_sorted["median_ns"], marker="o", label=str(impl))
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_xlabel("n (log scale)")
        ax.set_ylabel("median_ns (log scale)")
        ax.set_title(f"DLL: {op}")
        ax.grid(True, which="both", linestyle="--", alpha=0.4)
        ax.legend()

    fig.tight_layout()
    out_file = PLOTS_DIR / "doubly_linked_list_bench.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def main() -> None:
    plot_m5_memory(RESULTS_DIR / "m5_memory.csv")
    plot_m2_replay(RESULTS_DIR / "m2_replay.csv")
    plot_m1_stats(RESULTS_DIR / "m1_stats.csv")
    plot_dll_bench(RESULTS_DIR / "doubly_linked_list_bench.csv")


if __name__ == "__main__":
    main()
