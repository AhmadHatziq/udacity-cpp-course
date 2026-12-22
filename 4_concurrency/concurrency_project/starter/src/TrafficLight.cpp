#include <iostream>
#include <random>
#include <chrono>
#include <thread>
#include <utility>
#include "TrafficLight.h"

/* Implementation of class "MessageQueue" */

/* 
template <typename T>
T MessageQueue<T>::receive()
{
    // TODO: FP.5a : The method 'receive' should use std::unique_lock<std::mutex> and _condition.wait() 
    // to wait for and receive new messages and pull them from the queue using move semantics. 
    // The received object should then be returned by the receive function. 
}

template <typename T>
void MessageQueue<T>::send(T &&msg)
{
    // TODO: FP.4a : The method 'send' should use the mechanisms std::lock_guard<std::mutex> 
    // as well as _condition.notify_one() to add a new message to the queue and afterwards send a notification.
}
*/

// 'send()' is the producer. 'receive()' is the consumer. 
template <typename T> 
void MessageQueue<T>::send(T&& messageToSend)
{
    // FP.4a : The method 'send' should use the mechanisms std::lock_guard<std::mutex> 
    // as well as _condition.notify_one() to add a new message to the queue and afterwards send a notification
    
    {
        // Acquire mutex using lock_guard. Prevent other threads from using the same mutex to modifying the shared queue 
        std::lock_guard<std::mutex> lock(_mutex); 

        // Move the argument message to the back of the queue 
        _queue.push_back(std::move(messageToSend));
        
        // At the end of scope, mutex is automatically released via RAII
    }
    
    // Notify one waiting consumer thread via condition variable 
    // Consumer will acquire the mutex and evaluate predicate function before proceeding. 
    _condition.notify_one(); 
}

/* Implementation of class "TrafficLight" */

TrafficLight::TrafficLight()
{
    _currentPhase = TrafficLightPhase::red;
}

void TrafficLight::waitForGreen()
{
    // TODO:FP.5b : add the implementation of the method waitForGreen, in which an infinite while-loop 
    // runs and repeatedly calls the receive function on the message queue. 
    // Once it receives TrafficLightPhase::green, the method returns.
}

void TrafficLight::simulate()
{
    // TODO: FP.2b : Finally, the private method „cycleThroughPhases“ should be started in a thread when the public method „simulate“ is called. 
    // To do this, use the thread queue in the base class. 

    // cycleThroughPhases() has an infinite loop and must be called via a seperate thread. Else will be blocked forever 
    // Create a thread, launch `cycleThroughPhases()` and store the thread in the vector `threads`. 
    // TrafficLight inherits from TrafficObject class, which contains a protected `threads` object, which is a vector of threads objects.  

    // Access the inherited thread vector.

    // Construct a new std::thread inside the vector.
    // Pass a function pointer and `this` to the thread constructor 
    // Construct the thread directly into the vector via `emplace_back`
    threads.emplace_back(&TrafficLight::cycleThroughPhases, this); // Use `emplace_back` over `push_back` due to efficiency

}

TrafficLightPhase TrafficLight::getCurrentPhase()
{
    return _currentPhase;
}

// virtual function which is executed in a thread
void TrafficLight::cycleThroughPhases()
{
    // TODO: FP.2a : Implement the function with an infinite loop that measures the time between two loop cycles 
    // and toggles the current phase of the traffic light between red and green and sends an update method 
    // to the message queue using move semantics. The cycle duration should be a random value between 4 and 6 seconds. 
    // Also, the while-loop should use std::this_thread::sleep_for to wait 1ms between two cycles. 

    // Record the time at which the cycle starts
    auto lastUpdate = std::chrono::steady_clock::now();

    // Generate a random cycle duration between 4 and 6 seconds (in miliseconds)
    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<int> distribution(4000, 6000); // Define the ranges as 4000 - 6000 ms = 4 - 6 s 
    int random_cycle_duration = distribution(generator); // Unit is in ms

    // Start of infinite loop 
    while (true)
    {
        // Get the current time
        auto now = std::chrono::steady_clock::now();

        // Calculate elapsed time to ms
        auto elapsed = now - lastUpdate;
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

        // Check if sufficient time has passed to trigger phase change 
        if (elapsed_ms >= random_cycle_duration) {

            // NTS: Potential data race between getCurrentPhase() and cycleThroughPhases()
            // Toggle traffic light phase 
            if (_currentPhase == TrafficLightPhase::green) {
                _currentPhase = TrafficLightPhase::red; 
            } else if (_currentPhase == TrafficLightPhase::red){
                _currentPhase = TrafficLightPhase::green; 
            }

            // Send the updated phase to message queue
            // Note: MessageQueue class will be implemented in FP3 
            TrafficLightPhase phaseToSend = _currentPhase;
            _messageQueue.send(std::move(phaseToSend));

            // Reset timer after phase change
            lastUpdate = std::chrono::steady_clock::now();

            // Generate a new random duration 
            random_cycle_duration = distribution(generator);

        }

        // Wait 1ms between 2 cycles for periodic polling 
        // Will poll for the time duration to trigger a traffic light phase change 
        // Sleep for 1ms between loop iterations to avoid busy-waiting.
        // Periodically check whether the current phase duration has elapsed.
        std::this_thread::sleep_for(
            std::chrono::milliseconds(1)
        );
    }

}
