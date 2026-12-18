; ModuleID = 'test/ir/actual_out/actual_out10.ll'
source_filename = "test/ir/actual_out/actual_out10.ll"

define i32 @main() {
entry:
  %x = alloca i32, align 4
  store i32 0, ptr %x, align 4
  %y = alloca i32, align 4
  br i1 true, label %then, label %end

then:                                             ; preds = %entry
  %load_var = load i32, ptr %x, align 4
  %boolean = icmp ne i32 %load_var, 0
  br i1 %boolean, label %then1, label %end2

end:                                              ; preds = %end2, %entry
  %load_var3 = load i32, ptr %x, align 4
  %boolean4 = icmp ne i32 %load_var3, 0
  br i1 %boolean4, label %then5, label %end6

then1:                                            ; preds = %then
  ret i32 1

end2:                                             ; preds = %then
  store i32 2, ptr %y, align 4
  store i32 2, ptr %x, align 4
  br label %end

then5:                                            ; preds = %end
  %load_var7 = load i32, ptr %x, align 4
  %load_var8 = load i32, ptr %y, align 4
  %sum = add i32 %load_var7, %load_var8
  ret i32 %sum

end6:                                             ; preds = %end
  ret i32 0
}
