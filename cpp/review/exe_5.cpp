#include <iostream>
#include <string>
#include <utility>
#include <memory>
#include <vector>

namespace CityTransit
{
    // Pure virtual interface contract as base class (all = 0 methods and no member variables or implemented virtual functions)
    class Vehicle
    {
    public:
        virtual void start_engine() const = 0;
        virtual double calculate_trip_cost(double distance_km) const = 0;
        virtual std::string get_label() const = 0;
        
        // Mandatory virtual destructor so derived destructor run when deleted through a base pointer (Vehicle in this case)
        virtual ~Vehicle() = default;
    };

    // Concrete derived classes (IS-A relationship with inheritance from base pointer Vehicle)

    // Derived class 1: GasCar
    class GasCar : public Vehicle
    {
    private:
        std::string model;
        double fuel_rate_per_km;

    public:
        // Public constructor
        GasCar(std::string model, double fuel_rate) : model(std::move(model)), fuel_rate_per_km(fuel_rate)
        {
            std::cout << "[BUILT] Gas Car created.\n";
        }

        void start_engine() const override
        {
            std::cout << model << "(Gas): Roars to life!\n";
        }

        double calculate_trip_cost(double distance_km) const override
        {
            return distance_km * fuel_rate_per_km;
        }

        std::string get_label() const override
        {
            return model;
        }

        // Public overriden destructor
        ~GasCar() override { std::cout << "[DESTROYED] Gas Car retired.\n"; }
    };

    // Derived class 2: ElectricCar
    class ElectricCar : public Vehicle
    {
    private:
        std::string model;
        double kwh_rate_per_km;

    public:
        // Public constructor
        ElectricCar(std::string model, double kwh_rate) : model(std::move(model)), kwh_rate_per_km(kwh_rate)
        {
            std::cout << "[BUILT] Electric Car created.\n";
        }

        void start_engine() const override
        {
            std::cout << model << "(EV) Silently powers on!\n";
        }

        double calculate_trip_cost(double distance_km) const override
        {
            return distance_km * kwh_rate_per_km;
        }

        std::string get_label() const override
        {
            return model;
        }

        // Public overriden destructor
        ~ElectricCar() override { std::cout << "[DESTROYED] Electric Car retired.\n"; }
    };

    // Derived class 3: Bicycle
    class Bicycle : public Vehicle
    {
    private:
        std::string brand;
    
    public:
        // Public constructor with explicit keyword to prevent implicit type conversion on single parameter constructor
        explicit Bicycle(std::string brand) : brand(std::move(brand))
        {
            std::cout << "[BUILT] Bicycle created.\n";
        }

        void start_engine() const override
        {
            std::cout << brand << "has no engine. Start pedaling!\n";
        }

        double calculate_trip_cost(double) const override
        {
            return 0.0;
        }

        std::string get_label() const override
        {
            return brand;
        }

        // Public overriden destructor
        ~Bicycle() override { std::cout << "[DESTROYED] Bicycle retired.\n"; }
    };

    // Free functions
    void dispatch_trip(const Vehicle& vehicle, double distance_km)
    {
        vehicle.start_engine();
        
        std::cout << "[TRIP] Trip distance: " << distance_km << " on " << vehicle.get_label() 
            << " costs $" << vehicle.calculate_trip_cost(distance_km) << "\n\n";
    }
}

int main()
{
    // Vector of vehicle using base pointer
    std::vector<std::unique_ptr<CityTransit::Vehicle>> fleet;

    // Gas Car object (with std::move to transfer ownership to the std::vector (copy not allowed by unique_ptr))
    std::unique_ptr<CityTransit::GasCar> gas_car1 = std::make_unique<CityTransit::GasCar>("Toyota Camry", 6.0);
    fleet.push_back(std::move(gas_car1));

    // Electric car directly pushed using the rvalue
    fleet.push_back(std::make_unique<CityTransit::ElectricCar>("Tata Punch", 3.0));

    // Bicycle
    std::unique_ptr<CityTransit::Bicycle> bicycle_1 = std::make_unique<CityTransit::Bicycle>("Hercules Rocky 2.0");
    fleet.push_back(std::move(bicycle_1));

    std::unique_ptr<CityTransit::Bicycle> bicycle_2 = std::make_unique<CityTransit::Bicycle>("Avon Cycle");
    
    // Runtime polymorphic loop
    // Dispatch trip and calculate trip cost for each vehicle
    for (const auto& vehicle : fleet)
        CityTransit::dispatch_trip(*vehicle, 25.0);

    // Pointer reassignment check
    std::unique_ptr<CityTransit::Vehicle> active_ride = std::make_unique<CityTransit::GasCar>("Mustang GT", 25.0);
    active_ride = std::make_unique<CityTransit::Bicycle>("Hero Cycle");

    return 0;
}