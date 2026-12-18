; ModuleID = 'test/ir/actual_out/actual_out11.ll'
source_filename = "test/ir/actual_out/actual_out11.ll"

define i32 @helper() {
entry:
  br i1 false, label %then, label %end

then:                                             ; preds = %entry
  ret i32 1

end:                                              ; preds = %entry
  ret i32 0
}

define i32 @main() {
entry:
  %calltmp = call i32 @helper()
  ret i32 %calltmp

unreachable:                                      ; No predecessors!
  %unused = alloca i32, align 4
  store i32 5, ptr %unused, align 4
  %load_var = load i32, ptr %unused, align 4
  ret i32 %load_var
}
