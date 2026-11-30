from pathlib import Path
import matplotlib.pyplot as plt
import numpy as np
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
        try:
            parsed[k.strip()] = float(v.strip())
        except ValueError:
            continue
    return parsed


def load_csv_with_extra(csv_path: Path) -> pd.DataFrame | None:
    if not csv_path.exists():
        print(f"Skipping {csv_path} (not found)")
        return None
    df = pd.read_csv(csv_path)
    if df.empty:
        print(f"Skipping {csv_path} (empty)")
        return None
    if "extra" in df.columns:
        extra_df = pd.DataFrame(list(df["extra"].apply(parse_extra_kv)))
        df = pd.concat([df.reset_index(drop=True), extra_df], axis=1)
    return df


def format_n_ticks(ax: plt.Axes, ns: list[int]) -> None:
    labels = {100: "100", 1000: "1K", 10000: "10K", 100000: "100K", 1000000: "1M"}
    ax.set_xscale("log")
    ax.set_xticks(ns)
    ax.set_xticklabels([labels.get(int(x), str(int(x))) for x in ns])


def plot_dll_panels(df: pd.DataFrame) -> None:
    if "build_flags" in df.columns:
        preferred = df[df["build_flags"].astype(str).str.contains("counters=ON")]
        if not preferred.empty:
            df = preferred

    agg = (
        df.groupby(["operation", "impl", "n"], as_index=False)[["median_ns", "ns_per_op"]]
        .median()
        .sort_values("n")
    )
    all_ns = sorted(agg["n"].dropna().unique().astype(int).tolist())

    fig, axes = plt.subplots(2, 3, figsize=(16, 9))
    fig.suptitle("Predicted Big-O Complexity vs. Empirical Benchmark Results (doubly_linked_list_bench)")

    # 1. push_back
    ax = axes[0, 0]
    sub = agg[agg["operation"] == "push_back"]
    for impl in ["std_list", "custom_doubly_linked_list", "std_forward_list", "std_vector"]:
        g = sub[sub["impl"] == impl]
        if not g.empty:
            ax.plot(g["n"], g["ns_per_op"], marker="o", label=impl)
    ax.axhline(6.0, linestyle="--", color="black", linewidth=1.2, label="Predicted O(1) flat ref")
    format_n_ticks(ax, all_ns)
    ax.set_title("1. push_back (All Containers)")
    ax.set_ylabel("ns / op")
    ax.set_xlabel("Input Size N")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend(fontsize=8)

    # 2. pop_front
    ax = axes[0, 1]
    sub = agg[agg["operation"] == "pop_front"]
    for impl in ["std_list", "custom_doubly_linked_list", "std_forward_list"]:
        g = sub[sub["impl"] == impl]
        if not g.empty:
            ax.plot(g["n"], g["ns_per_op"], marker="o", label=impl)
    ax.axhline(10.0, linestyle="--", color="black", linewidth=1.2, label="Predicted O(1) flat ref")
    format_n_ticks(ax, all_ns)
    ax.set_title("2. pop_front (DLL & SLL)")
    ax.set_ylabel("ns / op")
    ax.set_xlabel("Input Size N")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend(fontsize=8)

    # 3. pop_front shift / vector (n <= 10000)
    ax = axes[0, 2]
    g_vec = agg[(agg["operation"] == "pop_front") & (agg["impl"] == "std_vector") & (agg["n"] <= 10000)]
    if not g_vec.empty:
        ax.plot(g_vec["n"], g_vec["ns_per_op"], marker="o", color="tab:red", label="std_vector (N<=10K)")
    if all_ns:
        ref_x = np.array(all_ns, dtype=float)
        ax.plot(ref_x, 0.5 * ref_x, linestyle="--", color="black", linewidth=1.2, label="Predicted O(K) ref")
    format_n_ticks(ax, all_ns)
    ax.set_yscale("log")
    ax.set_title("3. pop_front Shift (Vector)")
    ax.set_ylabel("ns / op (log scale)")
    ax.set_xlabel("Input Size N")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend(fontsize=8)

    # 4. erase (DLL)
    ax = axes[1, 0]
    sub = agg[agg["operation"] == "erase"]
    for impl in ["std_list", "custom_doubly_linked_list"]:
        g = sub[sub["impl"] == impl]
        if not g.empty:
            ax.plot(g["n"], g["ns_per_op"], marker="o", label=impl)
    ax.axhline(10.0, linestyle="--", color="black", linewidth=1.2, label="Predicted O(1) flat ref")
    format_n_ticks(ax, all_ns)
    ax.set_title("4. erase (DLL)")
    ax.set_ylabel("ns / op")
    ax.set_xlabel("Input Size N")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend(fontsize=8)

    # 5. erase (Vector & SLL, n <= 10000)
    ax = axes[1, 1]
    for impl, color in [("std_vector", "tab:red"), ("std_forward_list", "tab:orange")]:
        g = agg[(agg["operation"] == "erase") & (agg["impl"] == impl) & (agg["n"] <= 10000)]
        if not g.empty:
            ax.plot(g["n"], g["ns_per_op"], marker="o", color=color, label=f"{impl} (N<=10K)")
    if all_ns:
        ref_x = np.array(all_ns, dtype=float)
        ax.plot(ref_x, 0.4 * ref_x, linestyle="--", color="black", linewidth=1.2, label="Predicted O(K) ref")
    format_n_ticks(ax, all_ns)
    ax.set_yscale("log")
    ax.set_title("5. erase (Vector & SLL)")
    ax.set_ylabel("ns / op (log scale)")
    ax.set_xlabel("Input Size N")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend(fontsize=8)

    # 6. Full scan / traversal
    ax = axes[1, 2]
    sub = agg[agg["operation"] == "iterator_traversal"]
    for impl in ["std_list", "custom_doubly_linked_list", "std_forward_list", "std_vector"]:
        g = sub[sub["impl"] == impl]
        if not g.empty:
            ax.plot(g["n"], g["median_ns"], marker="o", label=impl)
    if all_ns:
        ref_x = np.array(all_ns, dtype=float)
        ax.plot(ref_x, 20.0 * ref_x, linestyle="--", color="black", linewidth=1.2, label="Predicted O(K) scan ref")
    format_n_ticks(ax, all_ns)
    ax.set_yscale("log")
    ax.set_title("6. Full Scan / Traverse")
    ax.set_ylabel("Total scan median_ns (log scale)")
    ax.set_xlabel("Input Size N")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend(fontsize=8)

    fig.tight_layout()
    out_file = PLOTS_DIR / "dll_results_6panel.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def plot_dll_predictions() -> None:
    ns = [100, 1000, 10000, 100000, 1000000]
    arr = np.array(ns, dtype=float)

    fig, axes = plt.subplots(2, 3, figsize=(16, 9))
    fig.suptitle("Predicted Big-O Complexity Curves (6 Isolated Cases)")

    specs = [
        (0, 0, np.full_like(arr, 6.0), False, "1. push_back (O(1) flat)", "ns / op", "O(1) flat"),
        (0, 1, np.full_like(arr, 10.0), False, "2. pop_front (O(1) head pop)", "ns / op", "O(1) head pop"),
        (0, 2, 0.5 * arr, True, "3. pop_front shift (O(K) linear)", "shift / cost units", "O(K) shift"),
        (1, 0, np.full_like(arr, 10.0), False, "4. erase DLL (O(1) unlink)", "ns / op", "O(1) unlink"),
        (1, 1, 0.4 * arr, True, "5. erase shift/scan (O(K) linear)", "scan/shift units", "O(K) scan/shift"),
        (1, 2, 2.0 * arr, True, "6. scan/visit (O(K) linear)", "scan/visit units", "O(K) scan"),
    ]
    for r, c, y, is_log, title, ylabel, leg in specs:
        ax = axes[r, c]
        ax.plot(arr, y, marker="o", label=leg)
        format_n_ticks(ax, ns)
        if is_log:
            ax.set_yscale("log")
        ax.set_title(title)
        ax.set_xlabel("Input Size N")
        ax.set_ylabel(ylabel)
        ax.grid(True, which="both", linestyle="--", alpha=0.35)
        ax.legend(fontsize=8)

    fig.tight_layout()
    out_file = PLOTS_DIR / "dll_predictions_6panel.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def plot_m5_bar_100k(df: pd.DataFrame) -> None:
    sub = df[df["n"] == 100000]
    if sub.empty or "bytes_per_order" not in sub.columns:
        return
    workloads = ["W1", "W2", "W3"]
    impls = ["main", "alt", "bst", "hash"]
    fig, axes = plt.subplots(1, 3, figsize=(15, 4.5))
    fig.suptitle("M5 memory: live heap bytes per stored order, N = 100,000")

    for ax, w in zip(axes, workloads):
        w_df = sub[sub["workload"] == w].set_index("impl")
        vals = [float(w_df.loc[i, "bytes_per_order"]) if i in w_df.index else 0.0 for i in impls]
        bars = ax.bar(impls, vals)
        ax.set_title(w)
        ax.set_ylabel("heap bytes per stored order")
        ax.grid(True, axis="y", linestyle="--", alpha=0.35)
        for b, v in zip(bars, vals):
            ax.text(b.get_x() + b.get_width() / 2, v, f"{v:.0f}", ha="center", va="bottom", fontsize=8)

    fig.tight_layout()
    out_file = PLOTS_DIR / "m5_bytes_per_order_100k.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def plot_m3_bar_100k(df: pd.DataFrame) -> None:
    sub = df[df["n"] == 100000]
    if sub.empty:
        return
    workloads = ["W1", "W2", "W3"]
    impls = ["main", "alt", "bst", "hash"]
    fig, axes = plt.subplots(1, 3, figsize=(15, 4.5))
    fig.suptitle("M3 alternatives: replay time per command, N = 100,000")

    for ax, w in zip(axes, workloads):
        w_df = sub[sub["workload"] == w].groupby("impl", as_index=True)["ns_per_op"].median()
        vals = [float(w_df.get(i, 0.0)) for i in impls]
        bars = ax.bar(impls, vals)
        ax.set_title(w)
        ax.set_ylabel("time per command (ns)")
        ax.grid(True, axis="y", linestyle="--", alpha=0.35)
        for b, v in zip(bars, vals):
            if v > 0:
                ax.text(b.get_x() + b.get_width() / 2, v, f"{v:,.0f}", ha="center", va="bottom", fontsize=8)

    fig.tight_layout()
    out_file = PLOTS_DIR / "m3_alternatives_100k.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def plot_m2_grid(df: pd.DataFrame) -> None:
    workloads = ["W1", "W2", "W3"]
    impls = ["main", "alt", "bst", "hash"]
    all_ns = sorted(df["n"].dropna().unique().astype(int).tolist())

    fig, axes = plt.subplots(2, 3, figsize=(16, 9))
    fig.suptitle("M2 scaling: time (top) and key comparisons (bottom) per command as N grows")

    for col, w in enumerate(workloads):
        w_df = df[df["workload"] == w].dropna(subset=["ns_per_op"])
        ax_top = axes[0, col]
        for impl in impls:
            g = w_df[w_df["impl"] == impl].sort_values("n")
            if not g.empty:
                ax_top.plot(g["n"], g["ns_per_op"], marker="o", label=impl)
        format_n_ticks(ax_top, all_ns)
        ax_top.set_yscale("log")
        ax_top.set_title(w)
        ax_top.set_ylabel("time per command (ns, log)")
        ax_top.set_xlabel("commands in the workload (N)")
        ax_top.grid(True, which="both", linestyle="--", alpha=0.35)
        ax_top.legend(fontsize=8)

        ax_bot = axes[1, col]
        for impl in ["main", "bst"]:
            g = w_df[w_df["impl"] == impl].sort_values("n")
            if not g.empty and "comparisons" in g.columns:
                ax_bot.plot(g["n"], g["comparisons"] / g["n"], marker="o", label=impl)
        format_n_ticks(ax_bot, all_ns)
        ax_bot.set_yscale("log")
        ax_bot.set_ylabel("comparisons per command (log)")
        ax_bot.set_xlabel("commands in the workload (N)")
        ax_bot.grid(True, which="both", linestyle="--", alpha=0.35)
        ax_bot.legend(fontsize=8)

    fig.tight_layout()
    out_file = PLOTS_DIR / "m2_scaling_grid.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def plot_m4_w2(df: pd.DataFrame) -> None:
    sub = df[(df["workload"] == "W2") & (df["impl"].isin(["main", "bst"]))].dropna(subset=["ns_per_op"])
    if sub.empty:
        return
    all_ns = sorted(sub["n"].dropna().unique().astype(int).tolist())
    fig, (ax_l, ax_r) = plt.subplots(1, 2, figsize=(12, 4.5))
    fig.suptitle("M4 worst case: W2, prices only rise (main vs. bst)")

    for impl in ["main", "bst"]:
        g = sub[sub["impl"] == impl].sort_values("n")
        if not g.empty:
            ax_l.plot(g["n"], g["ns_per_op"], marker="o", label=impl)
            ax_r.plot(g["n"], g["comparisons"] / g["n"], marker="o", label=impl)

    for ax, ylabel, title in [
        (ax_l, "time per command (ns, log)", "Time per Command"),
        (ax_r, "comparisons per command (log)", "Comparisons per Command"),
    ]:
        format_n_ticks(ax, all_ns)
        ax.set_yscale("log")
        ax.set_ylabel(ylabel)
        ax.set_xlabel("commands in the workload (N)")
        ax.set_title(title)
        ax.grid(True, which="both", linestyle="--", alpha=0.35)
        ax.legend()

    fig.tight_layout()
    out_file = PLOTS_DIR / "m4_w2_worst_case.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def plot_m1_commands(df: pd.DataFrame) -> None:
    if "command" not in df.columns or "avg_comparisons" not in df.columns:
        return
    workloads = sorted(df["workload"].dropna().unique().tolist())
    fig, axes = plt.subplots(1, len(workloads), figsize=(6 * len(workloads), 4.5), squeeze=False)
    fig.suptitle("M1: average key comparisons per command type")

    for idx, w in enumerate(workloads):
        ax = axes[0, idx]
        sub = df[df["workload"] == w]
        piv = sub.pivot_table(index="command", columns="impl", values="avg_comparisons", aggfunc="mean")
        piv.plot(kind="bar", ax=ax)
        ax.set_title(w)
        ax.set_ylabel("average comparisons per command")
        ax.grid(True, axis="y", linestyle="--", alpha=0.35)
        ax.tick_params(axis="x", rotation=30)

    fig.tight_layout()
    out_file = PLOTS_DIR / "m1_avg_comparisons.png"
    fig.savefig(out_file, dpi=200)
    plt.close(fig)
    print(f"Saved {out_file}")


def main() -> None:
    plot_dll_predictions()

    dll_df = load_csv_with_extra(RESULTS_DIR / "doubly_linked_list_bench.csv")
    if dll_df is not None:
        plot_dll_panels(dll_df)

    m5_df = load_csv_with_extra(RESULTS_DIR / "m5_memory.csv")
    if m5_df is not None:
        plot_m5_bar_100k(m5_df)

    m2_df = load_csv_with_extra(RESULTS_DIR / "m2_replay.csv")
    if m2_df is not None:
        plot_m3_bar_100k(m2_df)
        plot_m2_grid(m2_df)
        plot_m4_w2(m2_df)

    m1_df = load_csv_with_extra(RESULTS_DIR / "m1_stats.csv")
    if m1_df is not None:
        plot_m1_commands(m1_df)


if __name__ == "__main__":
    main()
