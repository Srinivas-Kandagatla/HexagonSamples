# Smallest useful Mojo-on-Hexagon kernel: elementwise add in float32.
# Compile to LLVM IR with tools/mojo2hex.sh (see mojo-hexagon repo) and
# feed the IR straight to clang --target=hexagon.

comptime P = Pointer[Float32, MutUntrackedOrigin]

@export("mojo_vec_add_f32")
def mojo_vec_add_f32(n: Int32, x: P, y: P) abi("C"):
    var i = 0
    # HVX vector = 128 bytes = 32 float32 lanes.
    while i + 32 <= Int(n):
        var vx = x.unsafe_offset(i).unsafe_load[width=32, alignment=128]()
        var vy = y.unsafe_offset(i).unsafe_load[width=32, alignment=128]()
        y.unsafe_offset(i).unsafe_store[alignment=128](vx + vy)
        i += 32
    # Scalar tail.
    while i < Int(n):
        y[unsafe_offset=i] += x[unsafe_offset=i]
        i += 1
