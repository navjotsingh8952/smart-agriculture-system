package com.projects.smartagriculturesystem;

import android.content.pm.PackageManager;
import android.location.Address;
import android.location.Geocoder;
import android.location.Location;
import android.os.Bundle;
import android.os.Handler;
import android.util.Log;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;
import androidx.core.app.ActivityCompat;

import com.google.android.gms.location.FusedLocationProviderClient;
import com.google.android.gms.location.LocationServices;
import com.projects.smartagriculturesystem.models.DataModifiedModel;
import com.projects.smartagriculturesystem.models.weather.WeatherResponse;
import com.projects.smartagriculturesystem.retrofit.IotApiService;
import com.projects.smartagriculturesystem.retrofit.RetrofitClient;
import com.projects.smartagriculturesystem.retrofit.WeatherApiService;

import java.io.IOException;
import java.util.List;
import java.util.Locale;

import retrofit2.Call;
import retrofit2.Callback;
import retrofit2.Response;

public class MainActivity extends AppCompatActivity {

    private FusedLocationProviderClient fusedLocationClient;
    private static final String API_KEY = "a7ff49fdd94c43a2a0c55852241407";
    private static final String TAG = "WeatherAPI";

    private TextView tvWeatherLocationName;
    private TextView tvWeatherTemperature;
    private TextView tvLastUpdateTime;
    private TextView tvTemperature, tvHumidity, tvMoisture, tvPh,tvLight;
    private TextView tvNitrogen, tvPhosphorous, tvPotassium;
    ;

    private String lastUpdateTime;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        initializations();
        getDataFromServer(34);
        getLastKnownLocation();
    }

    private void initializations() {
        tvTemperature = findViewById(R.id.tvTemperature);
        tvHumidity = findViewById(R.id.tvHumidity);
        tvMoisture = findViewById(R.id.tvMoisture);
        tvLight = findViewById(R.id.tvLight);

        tvPh = findViewById(R.id.tvPh);
        tvNitrogen = findViewById(R.id.tvNitrogen);
        tvPhosphorous = findViewById(R.id.tvPhosphorous);
        tvPotassium = findViewById(R.id.tvPotassium);
        tvLastUpdateTime = findViewById(R.id.tvLastUpdateTime);
        lastUpdateTime = getString(R.string.last_update_time);

        tvWeatherLocationName = findViewById(R.id.tvWeatherLocationName);
        tvWeatherTemperature = findViewById(R.id.tvWeatherTemperature);
        fusedLocationClient = LocationServices.getFusedLocationProviderClient(this);
    }

    private void getLastKnownLocation() {
        if (ActivityCompat.checkSelfPermission(this, android.Manifest.permission.ACCESS_FINE_LOCATION) != PackageManager.PERMISSION_GRANTED && ActivityCompat.checkSelfPermission(this, android.Manifest.permission.ACCESS_COARSE_LOCATION) != PackageManager.PERMISSION_GRANTED) {
            ActivityCompat.requestPermissions(this, new String[]{android.Manifest.permission.ACCESS_FINE_LOCATION, android.Manifest.permission.ACCESS_COARSE_LOCATION}, 1);
            return;
        }
        fusedLocationClient.getLastLocation().addOnCompleteListener(task -> {
            if (task.isSuccessful() && task.getResult() != null) {
                Location location = task.getResult();
                double latitude = location.getLatitude();
                double longitude = location.getLongitude();

                // Use the latitude and longitude here
                System.out.println("Latitude: " + latitude);
                System.out.println("Longitude: " + longitude);

                getWeatherData(latitude + "," + longitude);
            } else {
                // Handle location not available
                System.out.println("Location not available");
            }
        });
    }

    private void getWeatherData(String location) {
        WeatherApiService weatherApiService = RetrofitClient.getWeatherApiService();
        Call<WeatherResponse> call = weatherApiService.getCurrentWeather(API_KEY, location, "no");

        call.enqueue(new Callback<WeatherResponse>() {
            @Override
            public void onResponse(Call<WeatherResponse> call, Response<WeatherResponse> response) {
                if (response.isSuccessful()) {
                    WeatherResponse weatherResponse = response.body();
                    if (weatherResponse != null) {
                        Log.d(TAG, "Location: " + weatherResponse.location.name);
                        Log.d(TAG, "Temperature: " + weatherResponse.current.temp_c + "°C");
                        tvWeatherLocationName.setText(weatherResponse.location.name);
                        tvWeatherTemperature.setText(weatherResponse.current.temp_c + " °C");
                    }
                } else {
                    Log.e(TAG, "Response Code: " + response.code());
                }
            }

            @Override
            public void onFailure(Call<WeatherResponse> call, Throwable t) {
                Log.e(TAG, "API Call Failed: " + t.getMessage());
            }
        });
    }

    private void getDataFromServer(int ID) {

        IotApiService iotApiService = RetrofitClient.getIotApiService();
        Call<DataModifiedModel> call = iotApiService.get_fields(ID, "android");

        call.enqueue(new Callback<DataModifiedModel>() {
            @Override
            public void onResponse(Call<DataModifiedModel> call, Response<DataModifiedModel> response) {
                DataModifiedModel dataModel = response.body();
                if (dataModel != null) {
                    tvTemperature.setText(dataModel.getField1().getValue() + " °C");
                    tvHumidity.setText(dataModel.getField2().getValue() + " %");
                    tvMoisture.setText(dataModel.getField3().getValue() + " %");
                    tvPh.setText(dataModel.getField4().getValue());
                    tvNitrogen.setText(dataModel.getField5().getValue() + " mg/kg");
                    tvPhosphorous.setText(dataModel.getField6().getValue() + " mg/kg");
                    tvPotassium.setText(dataModel.getField7().getValue() + " mg/kg");
                    tvLight.setText(dataModel.getField8().getValue());
                    tvLastUpdateTime.setText(String.format(lastUpdateTime, dataModel.getField1().getLast_update_time()));


                }
            }

            @Override
            public void onFailure(Call<DataModifiedModel> call, Throwable t) {

            }
        });
    }

    private String getLocationWithLatLong(String[] latLong) {
        Geocoder geocoder = new Geocoder(this, Locale.getDefault());
        List<Address> addresses = null;
        try {

            addresses = geocoder.getFromLocation(Double.parseDouble(latLong[0]),
                    Double.parseDouble(latLong[1]), 1);
            return addresses.get(0).getAddressLine(0);
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }


    Handler handler = new Handler();
    Runnable runnable;
    int delay = 5000;

    @Override
    protected void onResume() {
        handler.postDelayed(runnable = new Runnable() {
            public void run() {
                handler.postDelayed(runnable, delay);
                getDataFromServer(34);
            }
        }, delay);
        super.onResume();
    }

    @Override
    protected void onPause() {
        super.onPause();
        handler.removeCallbacks(runnable); //stop handler when activity not visible super.onPause();
    }


}