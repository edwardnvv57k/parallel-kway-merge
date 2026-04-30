import matplotlib.pyplot as plt
import results


# Helper: safe access (TBB optional)
def maybe(name):
    return getattr(results, name) if hasattr(results, name) else None

# Common styling
def plot_common(x, seq, kway, worklist, tbb, xlabel, title, filename):
    plt.figure()

    plt.plot(x, seq, marker="o", label="std::sort")
    plt.plot(x, kway, marker="s", label="K-way")
    plt.plot(x, worklist, marker="^", label="Worklist")

    if tbb is not None:
        plt.plot(x, tbb, marker="d", label="TBB")

    plt.xlabel(xlabel)
    plt.ylabel("Time (ms)")
    plt.title(title)
    plt.legend()
    plt.grid(True)

    plt.tight_layout()
    plt.savefig(filename)
    plt.show()

def plot_no_seq(x, kway, worklist, tbb, xlabel, title, filename):
    plt.figure()

    plt.plot(x, kway, marker='s', label='K-way')
    plt.plot(x, worklist, marker='^', label='Worklist')

    if tbb is not None:
        plt.plot(x, tbb, marker='d', label='TBB')

    plt.xlabel(xlabel)
    plt.ylabel("Time (ms)")
    plt.title(title + " (No std::sort)")
    plt.legend()
    plt.grid(True)

    plt.tight_layout()
    plt.savefig(filename)
    plt.show()


# Experiment 1: Size
plot_common(
    results.sizes,
    results.exp1_seq,
    results.exp1_kway,
    results.exp1_worklist,
    maybe("exp1_tbb"),
    "Array Size",
    "Array Size vs Time",
    "exp1_size.png",
)
plot_no_seq(
    results.sizes,
    results.exp1_kway,
    results.exp1_worklist,
    maybe("exp1_tbb"),
    "Array Size",
    "Array Size vs Time",
    "exp1_size_no_seq.png"
)

# Experiment 2: Threads
plot_common(
    results.threads,
    results.exp2_seq,
    results.exp2_kway,
    results.exp2_worklist,
    maybe("exp2_tbb"),
    "Number of Threads",
    "Threads vs Time",
    "exp2_threads.png",
)
plot_no_seq(
    results.threads,
    results.exp2_kway,
    results.exp2_worklist,
    maybe("exp2_tbb"),
    "Number of Threads",
    "Threads vs Time",
    "exp2_threads_no_seq.png"
)

# Experiment 3: Chunk Size
plt.figure()

plt.plot(results.chunks, results.exp3_kway, marker="s", label="K-way")
plt.plot(results.chunks, results.exp3_worklist, marker="^", label="Worklist")

if hasattr(results, "exp3_tbb"):
    plt.plot(results.chunks, results.exp3_tbb, marker="d", label="TBB")

plt.xscale("log")  # important for chunk size
plt.xlabel("Chunk Size (log scale)")
plt.ylabel("Time (ms)")
plt.title("Chunk Size vs Time")
plt.legend()
plt.grid(True)

plt.tight_layout()
plt.savefig("exp3_chunks.png")
plt.show()

plt.figure()

plt.plot(results.chunks, results.exp3_kway, marker='s', label='K-way')
plt.plot(results.chunks, results.exp3_worklist, marker='^', label='Worklist')

tbb = maybe("exp3_tbb")
if tbb is not None:
    plt.plot(results.chunks, tbb, marker='d', label='TBB')

plt.xscale('log')
plt.xlabel("Chunk Size (log scale)")
plt.ylabel("Time (ms)")
plt.title("Chunk Size vs Time (No std::sort)")
plt.legend()
plt.grid(True)

plt.tight_layout()
plt.savefig("exp3_chunks_no_seq.png")
plt.show()


# Experiment 4: Runs
plot_common(
    results.runs_list,
    results.exp4_seq,
    results.exp4_kway,
    results.exp4_worklist,
    maybe("exp4_tbb"),
    "Number of Runs",
    "Runs vs Time",
    "exp4_runs.png",
)
plot_no_seq(
    results.runs_list,
    results.exp4_kway,
    results.exp4_worklist,
    maybe("exp4_tbb"),
    "Number of Runs",
    "Runs vs Time",
    "exp4_runs_no_seq.png"
)
