#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "pasture.h"

namespace py = pybind11;

PYBIND11_MODULE(pasture_engine, m) {
    // Export the Sheep struct
    py::class_<Sheep>(m, "Sheep")
        .def_readonly("x", &Sheep::x)
        .def_readonly("y", &Sheep::y)
        .def_readonly("svx", &Sheep::svx)
        .def_readonly("svy", &Sheep::svy)
        .def_readonly("pvx", &Sheep::pvx)
        .def_readonly("pvy", &Sheep::pvy)
        .def_readonly("vx", &Sheep::vx)
        .def_readonly("vy", &Sheep::vy);
    
    py::class_<Fence>(m, "Fence")
        .def(py::init<float, float, float, float>())
        .def_readwrite("x1", &Fence::x1)
        .def_readwrite("y1", &Fence::y1)
        .def_readwrite("x2", &Fence::x2)
        .def_readwrite("y2", &Fence::y2);
    
    py::class_<Shepard>(m, "Shepard")
        .def_readonly("x", &Shepard::x)
        .def_readonly("y", &Shepard::y);

    // Export the Pasture class
    py::class_<Pasture>(m, "Pasture")
        .def(py::init<int, float, float, float, float, float, float, float, float, float, float, float, const std::vector<Fence>&>())
        .def("update", &Pasture::update)
        // REMOVE the semicolon after reference_internal
        .def("get_sheep", &Pasture::get_sheep, py::return_value_policy::reference_internal) 
        .def("get_dog", &Pasture::get_dog)
        .def("get_vector_observation", &Pasture::get_vector_observation)
        .def("get_score", &Pasture::get_score);
}