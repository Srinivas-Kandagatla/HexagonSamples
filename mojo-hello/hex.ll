; ModuleID = 'kernels.mojo'
source_filename = "kernels.mojo"
target triple = "hexagon-unknown-unknown-elf"

define dso_local void @mojo_vec_add_f32(i32 noundef %0, ptr noundef %1, ptr noundef %2) #0 {
  br label %4

4:                                                ; preds = %10, %3
  %5 = phi i32 [ 0, %3 ], [ %6, %10 ]
  %6 = add i32 %5, 32
  %7 = icmp sle i32 %6, %0
  br i1 %7, label %8, label %9

8:                                                ; preds = %4
  br label %10

9:                                                ; preds = %4
  br label %16

10:                                               ; preds = %8
  %11 = getelementptr inbounds float, ptr %1, i32 %5
  %12 = load <32 x float>, ptr %11, align 128
  %13 = getelementptr inbounds float, ptr %2, i32 %5
  %14 = load <32 x float>, ptr %13, align 128
  %15 = fadd contract <32 x float> %12, %14
  store <32 x float> %15, ptr %13, align 128
  br label %4

16:                                               ; preds = %9
  %17 = phi i32 [ %5, %9 ]
  br label %18

18:                                               ; preds = %23, %16
  %19 = phi i32 [ %17, %16 ], [ %29, %23 ]
  %20 = icmp slt i32 %19, %0
  br i1 %20, label %21, label %22

21:                                               ; preds = %18
  br label %23

22:                                               ; preds = %18
  br label %30

23:                                               ; preds = %21
  %24 = getelementptr inbounds float, ptr %2, i32 %19
  %25 = getelementptr inbounds float, ptr %1, i32 %19
  %26 = load float, ptr %25, align 4
  %27 = load float, ptr %24, align 4
  %28 = fadd contract float %27, %26
  store float %28, ptr %24, align 4
  %29 = add i32 %19, 1
  br label %18

30:                                               ; preds = %22
  ret void
}

attributes #0 = { nounwind }

!llvm.module.flags = !{!0}

!0 = !{i32 2, !"Debug Info Version", i32 3}
