package release

import "testing"

func TestVersions(t *testing.T) {
	for _, s := range []string{"", "1", "1.2", "1.2.3.4", "v1.2.3", "1.2.3+build", "1.2.3-beta", "01.2.3", "1.02.3", "1.2.03", "+1.2.3", "-1.2.3", "1..3", "1.2.3\n", "1.2.۳", "1.2.18446744073709551616"} {
		if Valid(s) || Newer(s, "0.0.0") || Newer("9.0.0", s) {
			t.Errorf("accepted %q", s)
		}
	}
	for _, pair := range [][2]string{{"0.0.0", "0.0.1"}, {"1.9.9", "1.10.0"}, {"1.10.99", "2.0.0"}, {"1.0.9", "1.0.10"}, {"9.0.0", "18446744073709551615.0.0"}} {
		a, b := pair[0], pair[1]
		if !Newer(b, a) || Newer(a, b) || Newer(a, a) {
			t.Errorf("ordering %s %s", a, b)
		}
	}
}
