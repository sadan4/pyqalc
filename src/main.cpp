#include <libqalculate/BuiltinFunctions.h>
#include <libqalculate/Calculator.h>
#include <libqalculate/Function.h>
#include <pybind11/pybind11.h>
#include <stdexcept>

#define STRINGIFY(x) #x
#define MACRO_STRINGIFY(x) STRINGIFY(x)

int add(int i, int j) { return i + j; }

namespace py = pybind11;

static Calculator *calc;

template <class Base> class DisabledFunction : public Base {
  std::string error_msg() const {
    const std::string name = this->name();
    return std::format("function {} is disabled", name);
  }

public:
  DisabledFunction() : Base() {}
  int calculate(MathStructure &, const MathStructure &,
                const EvaluationOptions &) override {
    const std::string msg = error_msg();
    throw std::runtime_error(msg);
  }
};
static DisabledFunction<ExportFunction> *disabled_export_function = nullptr;
static DisabledFunction<LoadFunction> *disabled_load_function = nullptr;

struct PyQalc {
  uint64_t m_timeout_ms = 10'000;
  EvaluationOptions m_eval_opts = [] {
    EvaluationOptions eo = default_user_evaluation_options;
    eo.parse_options.twos_complement = true;
    return eo;
  }();
  PrintOptions m_print_opts = default_print_options;
  bool allow_impure_expressions = false;

public:
  PyQalc() {
    if (!calc) {
      calc = new Calculator();
    }
  };
  void set_timeout_msec(uint64_t ms) { m_timeout_ms = ms; }
  uint64_t get_timeout_msec() const { return m_timeout_ms; }
  bool load_exchange_rates() {
    auto ret = calc->loadExchangeRates();
    // replace_funcs();
    return ret;
  }
  bool load_global_defs() {
    auto ret = calc->loadGlobalDefinitions();
    // replace_funcs();
    return ret;
  }
  bool load_local_defs() {
    auto ret = calc->loadLocalDefinitions();
    // replace_funcs();
    return ret;
  }
  void init_everything() {
    load_exchange_rates();
    load_global_defs();
    load_local_defs();
    // replace_funcs();
  }
  void use_twos_complement_for_bin(bool use) {
    m_eval_opts.parse_options.twos_complement = use;
  }
  bool get_twos_complement_for_bin() const {
    return m_eval_opts.parse_options.twos_complement;
  }
  void use_twos_complement_for_hex(bool use) {
    m_eval_opts.parse_options.hexadecimal_twos_complement = use;
  }
  bool get_twos_complement_for_hex() const {
    return m_eval_opts.parse_options.hexadecimal_twos_complement;
  }
  void set_allow_impure_expressions(bool allow) {
    allow_impure_expressions = allow;
  }
  static void enable_sandboxing() {
    if (!calc) {
      calc = new Calculator();
    }
    if (!disabled_export_function) {
      disabled_export_function = new DisabledFunction<ExportFunction>();
    }
    if (!disabled_load_function) {
      disabled_load_function = new DisabledFunction<LoadFunction>();
    }
    calc->addFunction(disabled_export_function);
    calc->addFunction(disabled_load_function);
  }
  bool get_allow_impure_expressions() const { return allow_impure_expressions; }
  std::string calculate_and_print(std::string expr) {
    py::gil_scoped_release release; // dont take gil while doing calculation so
                                    // we can be threaded on the python side
    if (!allow_impure_expressions &&
        expression_contains_save_function(expr, m_eval_opts.parse_options)) {
      throw std::runtime_error("expression is not pure");
    }
    std::string result = calc->calculateAndPrint(
        std::move(expr), m_timeout_ms, m_eval_opts, m_print_opts, nullptr);
    return result;
  }
  int test_gil_sleep(int a, int b, int ms) {
    py::gil_scoped_release release;
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    return a + b;
  }
};

PYBIND11_MODULE(pyqalc, m) {
  m.doc() = R"pbdoc(
        Pybind11 example plugin
        -----------------------

        .. currentmodule:: pyqalc

        .. autosummary::
           :toctree: _generate

           add
           subtract
    )pbdoc";

  py::class_<PyQalc>(m, "PyQalc")
      .def(py::init<>())
      .def("load_exchange_rates", &PyQalc::load_exchange_rates)
      .def("load_global_defs", &PyQalc::load_global_defs)
      .def("load_local_defs", &PyQalc::load_local_defs)
      .def("init_everything", &PyQalc::init_everything)
      .def("set_timeout_msec", &PyQalc::set_timeout_msec)
      .def("get_timeout_msec", &PyQalc::get_timeout_msec)
      .def("calculate_and_print", &PyQalc::calculate_and_print)
      .def("use_twos_complement_for_bin", &PyQalc::use_twos_complement_for_bin)
      .def("get_twos_complement_for_bin", &PyQalc::get_twos_complement_for_bin)
      .def("use_twos_complement_for_hex", &PyQalc::use_twos_complement_for_hex)
      .def("get_twos_complement_for_hex", &PyQalc::get_twos_complement_for_hex)
      .def("set_allow_impure_expressions",
           &PyQalc::set_allow_impure_expressions)
      .def("get_allow_impure_expressions",
           &PyQalc::get_allow_impure_expressions)
      .def("test_gil_sleep", &PyQalc::test_gil_sleep)
      // comment to avoid the semicolon being added to same line
      ;
  m.def("enable_sandboxing", &PyQalc::enable_sandboxing);
#ifdef VERSION_INFO
  m.attr("__version__") = MACRO_STRINGIFY(VERSION_INFO);
#else
  m.attr("__version__") = "dev";
#endif
}