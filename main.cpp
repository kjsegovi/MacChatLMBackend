#include <iostream>
#include "models/llm_calls.h"
#include "models/models.h"
#include <vector>

using namespace std;

int main() {
    cout << "Hello there, curling health real quick..." << endl;
    vector<ModelConfig> models = get_models();

    ModelConfig model = models[0];
    int return_status = llm_health_check(model);

    cout << "The status was " << return_status << endl;
    cout << "Curling simple query {What is the largest animal}" << endl;

    string query = "What is the largest animal";
    ModelResponse query_response{};

    query_response = llm_call(model, query);
    cout << "The query status code is: " << query_response.status_code << endl;
    cout << "The query response is: " << query_response.response << endl;

    return 0;
}