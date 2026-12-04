#include <iostream>
#include <string>
#include <vector>
#include <utility>

// The automotive market place with Factory, Showroom and Customer Garage
namespace AutoMarket
{
    class Vehicle
    {
    private:
        std::string vin;
        std::string model_name;
        std::vector<std::string> service_history;

    public:
        // Public Constructor
        Vehicle(std::string v_in, std::string v_name, std::vector<std::string> v_service) 
            : vin(std::move(v_in)), model_name(std::move(v_name)), service_history(std::move(v_service)) {}

        // Add new service records to service history of the vehicle
        void add_service_record(std::string record)
        {
            service_history.push_back(std::move(record));
        }

        // Print the service history
        void print_summary() const
        {
            std::cout << "ID: " << vin << " Name: " << model_name << "\nRecords:\n";

            int i = 0;
            for (const std::string& record : service_history)
                std::cout << i++ << ": " << record << "\n";
        }
    };

    class Dealership
    {
    private:
        std::string name;
        std::vector<Vehicle> inventory;

    public:
        // Public constructor
        Dealership(std::string d_name) : name(std::move(d_name)) {}

        // Copy vehicle (deep copy the vehicle and push into inventory as a new object)
        void receive_vehicle(const Vehicle& v)
        {
            inventory.push_back(v);
            std::cout << "[COPY] Cloned vehicle into showroom.\n";
        }

        // Move vehicle (move the vehicle to the inventory and destroy the original object)
        void receive_vehicle(const Vehicle&& v)
        {
            inventory.push_back(std::move(v));
            std::cout << "[MOVE] Moved vehicle into showroom.\n";
        }

        // Move the last element to a variable then destroy the last place inside the inventory vector
        Vehicle sell_latest_vehicle()
        {
            Vehicle latest_vehicle = std::move(inventory.back());
            inventory.pop_back();

            return latest_vehicle;
        }

        size_t get_inventory_count() const
        {
            return inventory.size();
        }
    };
}

int main()
{
    // Create a dealership for vehicles
    AutoMarket::Dealership d1("City Motors");

    // Create a vehicle
    AutoMarket::Vehicle car1("0001", "Mustang GT", {"Tire Upgrades", "Break Pedal Repair"});
    
    // Sending car 1 to City Motors by lvalue and checking servicing summary
    d1.receive_vehicle(car1);
    car1.print_summary();

    // Temporary vehicle passed as rvalue
    d1.receive_vehicle(AutoMarket::Vehicle("0002", "Toyota Camry", {"Inspection"}));

    // Passing car 1 as explicit rvalue with std::move
    d1.receive_vehicle(std::move(car1));

    AutoMarket::Vehicle sold = d1.sell_latest_vehicle();
    sold.print_summary();

    return 0;
}