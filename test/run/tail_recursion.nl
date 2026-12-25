func f(int n) -> void {
    f(n);
}
try { f(1); } catch (string e) { print("caught: ", e); }
func a(int n) -> void { b(n); }
func b(int n) -> void { a(n); }
try { a(1); } catch (string e) { print("caught: ", e); }
class C {
    public func v(int n) -> void { this.v(n); }
}
try { C {}.v(1); } catch (string e) { print("caught: ", e); }
func go(func(int) -> void g) -> void { g(1); }
func again(int n) -> void { go(again); }
try { again(1); } catch (string e) { print("caught: ", e); }
