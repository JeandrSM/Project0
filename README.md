# Narrow Bridge

A simulation is executed for the following problem. There is a narrow bridge that connects two sectors of the city (East and West). It is outdated because it only allows one car to pass at a time in a single direction.

To handle this, the following 3 modes are implemented:

-Carnage: A car can only enter the bridge if it is empty or if the vehicles already on it are traveling in the same direction.

-Traffic Light: Traffic lights at the bridge entrances alternate allowing passage in one direction for a given amount of time.

-Traffic Officers: Traffic officers control the bridge by allowing a certain number of cars to pass in one direction, alternating turns. However, they may switch earlier if there are no vehicles in the current direction but there are in the opposite one.

In any mode, ambulances have priority when crossing

How to Run It

In the config file, you will find the following:
# Important: 
Even if the mode being simulated does not require a parameter (for example, Carnage and traffic light timing), it is important to assign any value to those parameters

# Bridge configuration
bridge_length = 20                  # Number of cells that make up the bridge
mode = 2                            # Bridge management mode (1. Carnage, 2. Traffic Light, 3. Traffic Officers)

# WEST -> EAST parameters
arrival_time_WEST = 3               # Average arrival time of cars going west -> east
avg_speed_WEST = 8.0                # Average speed of cars crossing the bridge
min_speed_WEST = 5.0                # Minimum possible speed
max_speed_WEST = 12.0               # Maximum possible speed
ambulance_percentage_WEST = 10      # Probability that a generated vehicle is an ambulance
Ki_WEST = 3                         # Number of cars the West officer allows before switching turns
green_light_WEST = 5                # Seconds the West traffic light stays green

# EAST -> WEST parameters
arrival_time_EAST = 2               # Average arrival time of cars going east -> west
avg_speed_EAST = 9.0                # Average speed of cars crossing the bridge
min_speed_EAST = 6.0                # Minimum possible speed
max_speed_EAST = 14.0               # Maximum possible speed
ambulance_percentage_EAST = 20      # Probability that a generated vehicle is an ambulance
Ki_EAST = 4                         # Number of cars the East officer allows before switching turns
green_light_EAST = 6                # Seconds the East traffic light stays green

Run the Code

GUI library:
sudo apt install libgtk-3-dev

Compile and run:
make
./bridge

To stop the simulation: The simulation itself does not have an end; to stop it, you need to close the GUI and press Ctrl + Z in the console